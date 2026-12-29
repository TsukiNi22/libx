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
##  @file Pty.cpp

File Description:
##  Pseudo console and its process (ConPTY)
\**************************************************************/

#define _Attribute
#define _Exception
#ifndef NOMINMAX
    #define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <utils/utils.hpp>
#include "x/term/pty/options.hpp"
#include "x/term/pty/Pty.hpp"
#include <windows.h>
#include <condition_variable>
#include <filesystem>
#include <pthread.h>
#include <algorithm>
#include <cstdlib>
#include <thread>
#include <mutex>

static constexpr std::chrono::milliseconds KILL_DELAY{1500}; // between the console closed and the kill
static constexpr std::chrono::milliseconds PIPE_STEP{5}; // a pipe can not be waited on
static constexpr std::size_t PENDING_LIMIT = 16U * 1024U * 1024U; // input a process never reads
static constexpr DWORD_PTR ATTRIBUTE_PSEUDOCONSOLE = 0x00020016; // missing from old headers

// ConPTY, asked at run time: absent before Windows 10 1809
using Console = void*;
// xstyle: ignore-next 1 CPP-C-CAST (function pointer type, not a cast)
using CreateConsole = HRESULT (WINAPI*)(COORD, HANDLE, HANDLE, DWORD, Console*);
// xstyle: ignore-next 1 CPP-C-CAST (function pointer type, not a cast)
using ResizeConsole = HRESULT (WINAPI*)(Console, COORD);
// xstyle: ignore-next 1 CPP-C-CAST (function pointer type, not a cast)
using CloseConsole = void (WINAPI*)(Console);

template<typename Fn>
static Fn kernel_(const char* name)
{
    return reinterpret_cast<Fn>(reinterpret_cast<void*>(::GetProcAddress(::GetModuleHandleW(L"kernel32.dll"), name)));
}

struct x::term::Pty::State {
    HANDLE input = nullptr; // written by us
    HANDLE output = nullptr; // read by us
    HANDLE process = nullptr;
    HANDLE job = nullptr; // the process and its children
    Console console = nullptr;
    DWORD pid = 0;
    std::string pending; // input not yet taken by the pipe
    std::size_t writing = 0; // bytes the writer took and the pipe has not
    std::size_t lost = 0; // bytes of input which never will be
    std::optional<int> exit;
    std::mutex mutex;
    std::condition_variable_any queued;
    std::condition_variable_any ended;
    std::jthread writer;
    std::jthread closer;
    std::jthread killer;
};

static std::wstring wide_(const std::string& text)
{
    return std::filesystem::path(std::u8string(text.begin(), text.end())).wstring();
}

static std::string narrow_(const std::wstring& text)
{
    const std::u8string utf8 = std::filesystem::path(text).u8string();

    return std::string(utf8.begin(), utf8.end());
}

_noreturn static void fail_(const std::string& call)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::Process, call + " failed: error " + std::to_string(::GetLastError()));
}

static void close_(HANDLE& handle)
{
    if (handle != nullptr) ::CloseHandle(handle);
    handle = nullptr;
}

static COORD coord_(const x::term::Size size)
{
    const x::term::Size clamped = x::term::platform::clamp_size(size);

    return {static_cast<SHORT>(clamped.cols), static_cast<SHORT>(clamped.rows)};
}

// The quoting rules of the C runtime: backslashes double only before a quote
static void append_argument_(const std::wstring& argument, std::wstring& line)
{
    std::size_t backslashes = 0;

    if (!line.empty()) line += L' ';
    if (!argument.empty() && argument.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
        line += argument;
        return;
    }
    line += L'"';
    for (const wchar_t c: argument) {
        if (c == L'\\') {++backslashes; continue;}
        line.append(c == L'"' ? backslashes * 2 + 1 : backslashes, L'\\');
        backslashes = 0;
        line += c;
    }
    line.append(backslashes * 2, L'\\');
    line += L'"';
}

// "name=value\0...\0\0"
static std::wstring environment_block_(const x::term::PtyOptions& options)
{
    std::vector<std::string> current;
    wchar_t* block = ::GetEnvironmentStringsW();
    std::wstring out;

    for (const wchar_t* entry = block; entry != nullptr && *entry != L'\0'; entry += std::wcslen(entry) + 1)
        current.push_back(narrow_(entry));
    if (block != nullptr) ::FreeEnvironmentStringsW(block);
    for (const auto &[name, value]: x::term::platform::child_environment(current, options)) {
        out += wide_(name + "=" + value);
        out += L'\0';
    }
    out += L'\0';
    return out;
}

// The caller holds the mutex: the console closed once, on its own thread (it waits for its output to be read)
static void close_console_(x::term::Pty::State& state)
{
    if (state.console == nullptr) return;
    state.closer = std::jthread([console = state.console] {kernel_<CloseConsole>("ClosePseudoConsole")(console);});
    state.console = nullptr;
}

// The caller holds the mutex
static void reap_(x::term::Pty::State& state)
{
    DWORD code = 0;

    if (state.process == nullptr || state.exit) return;
    if (::WaitForSingleObject(state.process, 0) != WAIT_OBJECT_0) return;
    ::GetExitCodeProcess(state.process, &code);
    state.exit = static_cast<int>(code);
    state.ended.notify_all();
}

static void write_input_(std::stop_token stop, x::term::Pty::State& state)
{
    while (true) {
        std::string bytes;
        {
            std::unique_lock<std::mutex> lock(state.mutex);

            // Stopped: the terminal is being destroyed
            if (!state.queued.wait(lock, stop, [&state] {return !state.pending.empty();})) return;
            bytes.swap(state.pending);
            state.writing = bytes.size();
        }
        std::size_t sent = 0;

        while (sent < bytes.size()) {
            DWORD written = 0;

            // Failed: the console is gone, or the write was cancelled
            if (!::WriteFile(state.input, bytes.data() + sent, static_cast<DWORD>(bytes.size() - sent), &written, nullptr)) break;
            sent += written;
        }
        const std::lock_guard<std::mutex> lock(state.mutex);

        state.writing = 0;
        state.lost += bytes.size() - sent;
    }
}

bool x::term::Pty::available(void) // xstyle: ignore CPP-SINGLE-STATEMENT (kernel_ is private to this file)
{
    return kernel_<CreateConsole>("CreatePseudoConsole") != nullptr;
}

std::string x::term::default_shell(void)
{
    const char* shell = std::getenv("COMSPEC");

    return shell != nullptr && *shell != '\0' ? shell : "cmd.exe";
}

x::term::Pty::Pty()
: _state{std::make_unique<x::term::Pty::State>()}
{
    /* Nothing */
}

x::term::Pty::~Pty()
{
    x::term::Pty::State& state = *this->_state;

    state.killer = {};
    if (state.writer.joinable()) {
        state.writer.request_stop();
        (void)::CancelSynchronousIo(::pthread_gethandle(state.writer.native_handle())); // blocked on a full pipe
        state.writer.join();
    }
    // Our end closed first: closing the console never waits for a reader then
    close_(state.output);
    close_console_(state);
    if (state.job != nullptr) ::TerminateJobObject(state.job, 1);
    state.closer = {};
    close_(state.input);
    close_(state.process);
    close_(state.job);
}

void x::term::Pty::start(const x::term::PtyOptions& options)
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);
    const CreateConsole create = kernel_<CreateConsole>("CreatePseudoConsole");

    if (state.process != nullptr) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "terminal already started");
    if (create == nullptr) throw utils::exception::ErrorException(utils::exception::InternalCode::CliTTY, "no pseudo console before Windows 10 1809");

    HANDLE console_input = nullptr;
    HANDLE console_output = nullptr;
    if (!::CreatePipe(&console_input, &state.input, nullptr, 0)) fail_("CreatePipe");
    if (!::CreatePipe(&state.output, &console_output, nullptr, 0)) {
        close_(console_input);
        close_(state.input);
        fail_("CreatePipe");
    }
    const HRESULT result = create(coord_(options.size), console_input, console_output, 0, &state.console);
    close_(console_input); // the console keeps its own copies
    close_(console_output);
    if (FAILED(result)) {
        state.console = nullptr;
        close_(state.input);
        close_(state.output);
        fail_("CreatePseudoConsole");
    }

    SIZE_T size = 0;
    ::InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<char> attributes(size);
    STARTUPINFOEXW startup = {};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES; // none: or the redirections of this process are inherited
    startup.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributes.data());

    std::wstring line;
    append_argument_(wide_(options.program.empty() ? x::term::default_shell() : options.program), line);
    for (const std::string& argument: options.arguments)
        append_argument_(wide_(argument), line);
    std::wstring environment = environment_block_(options);
    const std::wstring folder = options.folder.wstring();
    PROCESS_INFORMATION process = {};

    const bool listed = ::InitializeProcThreadAttributeList(startup.lpAttributeList, 1, 0, &size);
    const bool created = listed
        && ::UpdateProcThreadAttribute(startup.lpAttributeList, 0, ATTRIBUTE_PSEUDOCONSOLE, state.console, sizeof(Console), nullptr, nullptr)
        && ::CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE, EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT | CREATE_SUSPENDED,
            environment.data(), folder.empty() ? nullptr : folder.c_str(), &startup.StartupInfo, &process);
    const DWORD error = ::GetLastError();
    if (listed) ::DeleteProcThreadAttributeList(startup.lpAttributeList);
    if (!created) {
        close_(state.output);
        close_console_(state);
        close_(state.input);
        ::SetLastError(error);
        fail_("CreateProcessW");
    }

    // In the job before it runs: its children die with it
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {};
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    state.job = ::CreateJobObjectW(nullptr, nullptr);
    if (state.job != nullptr) {
        ::SetInformationJobObject(state.job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
        ::AssignProcessToJobObject(state.job, process.hProcess);
    }
    ::ResumeThread(process.hThread);
    ::CloseHandle(process.hThread);
    state.process = process.hProcess;
    state.pid = process.dwProcessId;
    state.writer = std::jthread([&state](std::stop_token stop) {write_input_(stop, state);});
}

std::size_t x::term::Pty::read(std::span<char> out, const std::chrono::milliseconds timeout)
{
    x::term::Pty::State& state = *this->_state;
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;

    if (state.output == nullptr) return x::term::IPty::CLOSED;
    while (true) {
        DWORD available = 0;

        // Broken pipe: the console is closed and everything was read
        if (!::PeekNamedPipe(state.output, nullptr, 0, nullptr, &available, nullptr)) return x::term::IPty::CLOSED;
        if (available > 0) {
            DWORD size = 0;

            if (!::ReadFile(state.output, out.data(), static_cast<DWORD>(std::min<std::size_t>(out.size(), available)), &size, nullptr)) return x::term::IPty::CLOSED;
            return size;
        }
        {
            // The program ended: its console is closed, what it still holds comes out of the pipe
            const std::lock_guard lock(state.mutex);
            reap_(state);
            if (state.exit) close_console_(state);
        }
        if (std::chrono::steady_clock::now() >= end) return 0;
        std::this_thread::sleep_for(PIPE_STEP);
    }
}

void x::term::Pty::write(std::string_view bytes)
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);

    if (state.console == nullptr || state.exit) {
        state.lost += bytes.size();
        return;
    }
    if (state.pending.size() + bytes.size() > PENDING_LIMIT)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "the process does not read its input");
    state.pending += bytes;
    state.queued.notify_all();
}

bool x::term::Pty::drain(const std::chrono::milliseconds timeout)
{
    x::term::Pty::State& state = *this->_state;
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;

    while (true) {
        {
            const std::lock_guard lock(state.mutex);

            if (state.pending.empty() && state.writing == 0) return state.lost == 0;
            if (state.console == nullptr || state.exit) return false;
        }
        if (std::chrono::steady_clock::now() >= end) return false;
        std::this_thread::sleep_for(PIPE_STEP);
    }
}

std::size_t x::term::Pty::queued(void) const
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);

    return state.pending.size() + state.writing;
}

void x::term::Pty::resize(const x::term::Size size)
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);

    if (state.console != nullptr) (void)kernel_<ResizeConsole>("ResizePseudoConsole")(state.console, coord_(size));
}

void x::term::Pty::terminate(void)
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);

    if (state.process == nullptr || state.killer.joinable()) return;
    close_console_(state); // the processes are told the console closes

    // What stays is killed after the delay
    state.killer = std::jthread([&state](std::stop_token stop) {
        std::unique_lock<std::mutex> waiting(state.mutex);

        state.ended.wait_for(waiting, stop, KILL_DELAY, [] {return false;});
        if (!stop.stop_requested() && state.job != nullptr) ::TerminateJobObject(state.job, 1);
    });
}

std::optional<int> x::term::Pty::exitCode(void)
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);

    reap_(state);
    return state.exit;
}

long long x::term::Pty::pid(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (state is private to this file)
{
    return this->_state->process == nullptr ? -1 : static_cast<long long>(this->_state->pid);
}

// ConPTY does not tell how the program reads
std::optional<x::term::LineMode> x::term::Pty::lineMode(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (same signature as on Linux)
{
    return std::nullopt;
}

// A pseudo console belongs to the process which made it: it can not be handed over
std::optional<x::term::PtyHandover> x::term::Pty::release(void) // xstyle: ignore CPP-SINGLE-STATEMENT (of the interface)
{
    return std::nullopt;
}

bool x::term::Pty::adopt(const x::term::PtyHandover&) // xstyle: ignore CPP-SINGLE-STATEMENT (of the interface)
{
    return false;
}

std::intptr_t x::term::Pty::handle(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (state is private to this file)
{
    return this->_state->output == nullptr ? -1 : reinterpret_cast<std::intptr_t>(this->_state->output);
}
