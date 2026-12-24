/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file spawn.cpp

File Description:
##  Programs started (run, left on their own, ordered), and the interrupts of an attached one
\**************************************************************/

#define _Attribute
#define _Exception
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/app/platform/windows/command_line.hpp"
#include "x/app/platform/windows/ntdll.hpp"
#include "x/app/platform/system.hpp"
#include "x/app/platform/child.hpp"
#include <algorithm>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstring>
#include <cwctype>
#include <io.h>

static constexpr UINT ENDED_CODE = 137; // as libutils::Process gives a program it kills

//----------------------------------------------------------------//
/* FUNCTION */

// Ctrl+C is for the program run: the caller waits for its end
static BOOL WINAPI ignored(const DWORD event)
{
    return event == CTRL_C_EVENT || event == CTRL_BREAK_EVENT;
}

void x::app::platform::hold_interrupts(const bool held) // xstyle: ignore CPP-SINGLE-STATEMENT (windows.h kept out of the header)
{
    (void)::SetConsoleCtrlHandler(ignored, held ? TRUE : FALSE);
}

static std::wstring wide(std::string_view text)
{
    return std::filesystem::path(std::u8string(text.begin(), text.end())).wstring();
}

// The names of the variables have no case on Windows, and a block is sorted by them
struct NameOrder {
    bool operator()(const std::wstring& left, const std::wstring& right) const {return std::ranges::lexicographical_compare(left, right, std::less<wint_t>(), std::towupper, std::towupper);};
};

static std::wstring environment_block(const std::map<std::string, std::string>& changed)
{
    std::map<std::wstring, std::wstring, NameOrder> variables;
    std::wstring block;
    wchar_t* strings = ::GetEnvironmentStringsW();

    for (const wchar_t* entry = strings; entry != nullptr && *entry != L'\0'; entry += std::wstring_view(entry).size() + 1) {
        const std::wstring_view text = entry;
        const std::size_t equal = text.find(L'=', 1); // "=C:=..." starts with one
        if (equal != std::wstring_view::npos) variables[std::wstring(text.substr(0, equal))] = std::wstring(text.substr(equal + 1));
    }
    if (strings != nullptr) (void)::FreeEnvironmentStringsW(strings);
    for (const auto &[name, value]: changed)
        variables[wide(name)] = wide(value);
    for (const auto &[name, value]: variables)
        block += name + L"=" + value + L'\0';
    return block + L'\0';
}

long long x::app::platform::detach(const std::string& path, const std::vector<std::string>& args, const x::app::DetachedOptions& options)
{
    const std::wstring program = wide(path);
    std::vector<std::string> words = {path};
    words.insert(words.end(), args.begin(), args.end());
    std::wstring line = x::app::platform::command_line(words);
    std::wstring block = environment_block(options.environment);
    const std::wstring folder = options.folder.wstring();
    const DWORD flags = CREATE_NEW_PROCESS_GROUP | CREATE_UNICODE_ENVIRONMENT | (options.console ? CREATE_NEW_CONSOLE : CREATE_NO_WINDOW);
    STARTUPINFOW startup = {};
    PROCESS_INFORMATION process = {};

    startup.cb = sizeof(startup);
    if (!::CreateProcessW(program.c_str(), line.data(), nullptr, nullptr, FALSE, flags, block.data(),
            folder.empty() ? nullptr : folder.c_str(), &startup, &process)) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process,
            "Cannot start " + path + ": error " + std::to_string(::GetLastError()));
    }
    (void)::CloseHandle(process.hThread);
    (void)::CloseHandle(process.hProcess);
    return static_cast<long long>(process.dwProcessId);
}

/* ------------------------------- programs run ------------------------------- */

/*
 * What the C runtime of the program reads in lpReserved2 to open its descriptors: their count, a byte of flags
 * each, then their handles
*/
static std::vector<BYTE> descriptors_block(const std::array<HANDLE, 5>& handles)
{
    constexpr int count = 5;
    std::vector<BYTE> block(sizeof(count) + count + count * sizeof(HANDLE));

    std::memcpy(block.data(), &count, sizeof(count));
    for (std::size_t i = 0; i < handles.size(); ++i) {
        const HANDLE handle = handles[i] != nullptr ? handles[i] : INVALID_HANDLE_VALUE;
        const DWORD type = handles[i] != nullptr ? ::GetFileType(handles[i]) : FILE_TYPE_UNKNOWN;
        // FOPEN, and FPIPE or FDEV
        const int flags = handles[i] == nullptr ? 0 : 0x01 | (type == FILE_TYPE_PIPE ? 0x08 : type == FILE_TYPE_CHAR ? 0x40 : 0);

        block[sizeof(count) + i] = static_cast<BYTE>(flags);
        std::memcpy(block.data() + sizeof(count) + count + i * sizeof(HANDLE), &handle, sizeof(handle));
    }
    return block;
}

/*
 * The standard handles and those of a channel, inheritable copies that are the only ones given to the program
*/
class Streams {
    private:
        std::array<HANDLE, 5> _copies = {nullptr, nullptr, nullptr, nullptr, nullptr};
        std::vector<BYTE> _descriptors; // of a channel
        std::vector<HANDLE> _list;
        std::vector<char> _attributes;

    public:
        STARTUPINFOEXW startup = {};

        // ------------ Function ---------- //
        _nodiscard inline bool inherited(void) const {return !this->_list.empty();};

        // ---------- Constructor --------- //
        Streams(const std::array<int, 3>& descriptors, const std::array<int, 2>& channel);
        Streams(const Streams& other) = delete;

        // ----------- Destructor --------- //
        ~Streams();
};

Streams::Streams(const std::array<int, 3>& descriptors, const std::array<int, 2>& channel)
{
    static constexpr std::array<DWORD, 3> standard = {STD_INPUT_HANDLE, STD_OUTPUT_HANDLE, STD_ERROR_HANDLE};
    SIZE_T size = 0;

    for (std::size_t i = 0; i < this->_copies.size(); ++i) {
        const int descriptor = i < 3 ? descriptors[i] : channel[i - 3];
        HANDLE handle = nullptr;

        if (descriptor >= 0) handle = reinterpret_cast<HANDLE>(::_get_osfhandle(descriptor));
        else if (i < 3) handle = ::GetStdHandle(standard[i]);
        if (handle == nullptr || handle == INVALID_HANDLE_VALUE) continue;
        if (::DuplicateHandle(::GetCurrentProcess(), handle, ::GetCurrentProcess(), &this->_copies[i], 0, TRUE, DUPLICATE_SAME_ACCESS))
            this->_list.push_back(this->_copies[i]);
    }
    (void)::InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    this->_attributes.resize(size);
    this->startup.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(this->_attributes.data());
    if (!::InitializeProcThreadAttributeList(this->startup.lpAttributeList, 1, 0, &size))
        this->startup.lpAttributeList = nullptr;
    if (this->startup.lpAttributeList == nullptr || (!this->_list.empty() && !::UpdateProcThreadAttribute(this->startup.lpAttributeList, 0,
            PROC_THREAD_ATTRIBUTE_HANDLE_LIST, this->_list.data(), this->_list.size() * sizeof(HANDLE), nullptr, nullptr))) {
        for (const HANDLE copy: this->_list)
            (void)::CloseHandle(copy);
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "No handles for a program");
    }
    this->startup.StartupInfo.cb = sizeof(this->startup);
    this->startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    this->startup.StartupInfo.hStdInput = this->_copies[0];
    this->startup.StartupInfo.hStdOutput = this->_copies[1];
    this->startup.StartupInfo.hStdError = this->_copies[2];
    if (channel[0] < 0 && channel[1] < 0) return;
    this->_descriptors = descriptors_block(this->_copies);
    this->startup.StartupInfo.cbReserved2 = static_cast<WORD>(this->_descriptors.size());
    this->startup.StartupInfo.lpReserved2 = this->_descriptors.data();
}

Streams::~Streams()
{
    ::DeleteProcThreadAttributeList(this->startup.lpAttributeList);
    for (const HANDLE copy: this->_list)
        (void)::CloseHandle(copy); // the program has its own
}

// The job of a tree and its limits. A limit the system refuses is not applied
static HANDLE make_job(const x::app::CommandOptions& options)
{
    const HANDLE job = ::CreateJobObjectW(nullptr, nullptr);

    if (job == nullptr) throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "No job object");
    if (options.memoryMax > 0) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_JOB_MEMORY;
        limits.JobMemoryLimit = static_cast<SIZE_T>(options.memoryMax);
        (void)::SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
    }
    if (options.cpuShare > 0) {
        JOBOBJECT_CPU_RATE_CONTROL_INFORMATION rate = {};
        SYSTEM_INFO machine = {};
        ::GetSystemInfo(&machine);
        rate.ControlFlags = JOB_OBJECT_CPU_RATE_CONTROL_ENABLE | JOB_OBJECT_CPU_RATE_CONTROL_HARD_CAP;
        // In hundredths of a percent of the whole machine
        rate.CpuRate = static_cast<DWORD>(std::clamp<std::uint64_t>(std::uint64_t{options.cpuShare} * 100 / std::max<DWORD>(machine.dwNumberOfProcessors, 1), 1, 10000));
        (void)::SetInformationJobObject(job, JobObjectCpuRateControlInformation, &rate, sizeof(rate));
    }
    return job;
}

static std::wstring command_interpreter(void)
{
    std::array<wchar_t, MAX_PATH> folder = {};
    const UINT size = ::GetSystemDirectoryW(folder.data(), MAX_PATH); // never searched: nothing can take its place

    return std::wstring(folder.data(), size) + L"\\cmd.exe";
}

x::app::platform::Child x::app::platform::start_child(const std::string& path, const std::vector<std::string>& args, const std::array<int, 3>& descriptors, const x::app::CommandOptions& options, const std::array<int, 2>& channel)
{
    std::wstring program = wide(path);
    std::wstring line;
    x::app::platform::Child child;

    if (x::app::platform::cmd_script(path)) {
        line = x::app::platform::script_line(program, args);
        program = command_interpreter();
    } else {
        std::vector<std::string> words = {path};
        words.insert(words.end(), args.begin(), args.end());
        line = x::app::platform::plain_line(words);
    }

    Streams streams(descriptors, channel);
    std::wstring block = options.environment.empty() ? std::wstring() : environment_block(options.environment);
    const std::wstring folder = options.folder.wstring();
    PROCESS_INFORMATION process = {};

    child.tree = options.tree || options.memoryMax > 0 || options.cpuShare > 0;
    const HANDLE job = child.tree ? make_job(options) : nullptr;
    // Suspended: in its job before it can start a child of its own
    const DWORD flags = EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT | CREATE_SUSPENDED
        | (child.tree ? CREATE_NEW_PROCESS_GROUP : 0) | (options.background ? IDLE_PRIORITY_CLASS : 0)
        // A program without a console (a window) would see one open for each command it reads
        | (::GetConsoleWindow() == nullptr && descriptors[1] >= 0 ? CREATE_NO_WINDOW : 0);

    const bool created = ::CreateProcessW(program.c_str(), line.data(), nullptr, nullptr, streams.inherited() ? TRUE : FALSE, flags,
        block.empty() ? nullptr : block.data(), folder.empty() ? nullptr : folder.c_str(), &streams.startup.StartupInfo, &process);
    const DWORD reason = created ? 0 : ::GetLastError();

    if (!created || (job != nullptr && !::AssignProcessToJobObject(job, process.hProcess))) {
        const DWORD failure = created ? ::GetLastError() : reason;
        if (created) {
            (void)::TerminateProcess(process.hProcess, ENDED_CODE);
            (void)::CloseHandle(process.hThread);
            (void)::CloseHandle(process.hProcess);
        }
        if (job != nullptr) (void)::CloseHandle(job);
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "Cannot start " + path + ": error " + std::to_string(failure));
    }
    if (options.background) {
        using SetInformation = LONG(WINAPI*)(HANDLE, ULONG, PVOID, ULONG);
        const SetInformation set = x::app::platform::ntdll<SetInformation>("NtSetInformationProcess");
        ULONG lowest = 0; // IoPriorityVeryLow
        if (set != nullptr) (void)set(process.hProcess, 33, &lowest, sizeof(lowest)); // ProcessIoPriority
    }
    (void)::ResumeThread(process.hThread);
    (void)::CloseHandle(process.hThread);
    child.pid = static_cast<long long>(process.dwProcessId);
    child.process = reinterpret_cast<std::intptr_t>(process.hProcess);
    child.job = reinterpret_cast<std::intptr_t>(job);
    return child;
}

x::app::platform::ChannelEnds x::app::platform::new_channel(void)
{
    utils::encapsulation::Pipe to = x::app::platform::new_pipe(); // written here, read by the program
    utils::encapsulation::Pipe from = x::app::platform::new_pipe();
    x::app::platform::ChannelEnds ends;

    ends.ours.setFds({from.getRead(), to.getWrite()});
    ends.theirs.setFds({to.getRead(), from.getWrite()});
    to.clear();
    from.clear();
    return ends;
}

bool x::app::platform::channel_write(const int fd, std::string_view bytes)
{
    while (!bytes.empty()) {
        const ssize_t size = utils::platform::write(fd, bytes.data(), static_cast<std::size_t>(bytes.size()));
        if (size <= 0) return false;
        bytes.remove_prefix(static_cast<std::size_t>(size));
    }
    return true;
}

utils::encapsulation::Status x::app::platform::wait_child(x::app::platform::Child& child)
{
    const HANDLE process = reinterpret_cast<HANDLE>(child.process);
    utils::encapsulation::Status result;
    DWORD code = 0;

    if (::WaitForSingleObject(process, INFINITE) == WAIT_FAILED || !::GetExitCodeProcess(process, &code))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Waitpid, "No end of the program " + std::to_string(child.pid));
    (void)::CloseHandle(process);
    child.process = 0;
    result.exited = true; // no signal on Windows: always an exit code
    result.code = static_cast<int>(code);
    return result;
}

void x::app::platform::kill_child(x::app::platform::Child& child)
{
    const HANDLE process = reinterpret_cast<HANDLE>(child.process);

    if (process == nullptr) return;
    if (::TerminateProcess(process, ENDED_CODE)) (void)::WaitForSingleObject(process, INFINITE);
    (void)::CloseHandle(process);
    child.process = 0;
}

void x::app::platform::release_child(x::app::platform::Child& child)
{
    if (child.process != 0) (void)::CloseHandle(reinterpret_cast<HANDLE>(child.process));
    if (child.job != 0) (void)::CloseHandle(reinterpret_cast<HANDLE>(child.job)); // its processes keep running
    child.process = 0;
    child.job = 0;
}

/* ------------------------------- orders ------------------------------- */

// The windows of a process asked to close
struct Closing {
    DWORD pid = 0;
    int asked = 0;
};

static BOOL CALLBACK ask_window(HWND window, LPARAM data)
{
    Closing* closing = reinterpret_cast<Closing*>(data);
    DWORD pid = 0;

    (void)::GetWindowThreadProcessId(window, &pid);
    if (pid == closing->pid && ::PostMessageW(window, WM_CLOSE, 0, 0)) ++closing->asked;
    return TRUE;
}

bool x::app::platform::order_process(const long long pid, const x::app::platform::Order order)
{
    using Freeze = LONG(WINAPI*)(HANDLE);

    if (pid <= 4) return false; // the system itself
    if (order == x::app::platform::Order::Ask) {
        Closing closing = {.pid = static_cast<DWORD>(pid), .asked = 0};
        (void)::EnumWindows(ask_window, reinterpret_cast<LPARAM>(&closing));
        return closing.asked > 0; // without a window it cannot be asked
    }

    const HANDLE process = ::OpenProcess(order == x::app::platform::Order::Kill ? PROCESS_TERMINATE : PROCESS_SUSPEND_RESUME, FALSE, static_cast<DWORD>(pid));
    bool done = false;

    if (process == nullptr) return false;
    if (order == x::app::platform::Order::Kill) {
        done = ::TerminateProcess(process, ENDED_CODE) != 0;
    } else {
        const Freeze freeze = x::app::platform::ntdll<Freeze>(order == x::app::platform::Order::Pause ? "NtSuspendProcess" : "NtResumeProcess");
        done = freeze != nullptr && freeze(process) >= 0;
    }
    (void)::CloseHandle(process);
    return done;
}

bool x::app::platform::order_group(const x::app::platform::Child& child, const x::app::platform::Order order)
{
    const HANDLE job = reinterpret_cast<HANDLE>(child.job);

    if (job == nullptr) return false;
    if (order == x::app::platform::Order::Kill) return ::TerminateJobObject(job, ENDED_CODE) != 0;

    // A list of the processes of the job: its count, then their ids
    std::vector<std::uint64_t> buffer(8192);
    JOBOBJECT_BASIC_PROCESS_ID_LIST* list = reinterpret_cast<JOBOBJECT_BASIC_PROCESS_ID_LIST*>(buffer.data());
    bool done = true;

    if (!::QueryInformationJobObject(job, JobObjectBasicProcessIdList, list, static_cast<DWORD>(buffer.size() * sizeof(buffer[0])), nullptr)) return false;
    for (DWORD i = 0; i < list->NumberOfProcessIdsInList; ++i)
        done = x::app::platform::order_process(static_cast<long long>(list->ProcessIdList[i]), order) && done;
    return done;
}
