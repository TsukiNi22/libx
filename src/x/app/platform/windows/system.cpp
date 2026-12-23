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
##  @file system.cpp

File Description:
##  System calls of x::app (Windows)
\**************************************************************/

// xstyle: ignore-next 1 CPP-INCLUDE-ORDER (windows.h first)
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/app/doctor/Doctor.hpp"
#include "x/app/system.hpp"
#include "x/app/open.hpp"
#include <system_error>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdlib.h>
#include <fcntl.h>
#include <io.h>

_cold static std::string failure(const std::filesystem::path& file)
{
    return file.string() + ": " + std::system_category().message(static_cast<int>(::GetLastError()));
}

static std::wstring wide(const std::string& text)
{
    const int size = ::MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring result(static_cast<std::size_t>(size), L'\0');

    (void)::MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), size);
    return result;
}

static bool write_all(HANDLE file, std::string_view content)
{
    while (!content.empty()) {
        const DWORD size = static_cast<DWORD>(content.size() > 0x10000000 ? 0x10000000 : content.size());
        DWORD written = 0;
        if (!::WriteFile(file, content.data(), size, &written, nullptr) || written == 0) return false;
        content.remove_prefix(written);
    }
    return true;
}

std::optional<std::filesystem::path> x::app::platform::environment_path(const std::string& name)
{
    const wchar_t* value = ::_wgetenv(wide(name).c_str());

    if (value == nullptr || *value == L'\0') return std::nullopt;
    return std::filesystem::path(value);
}

void x::app::set_environment(const std::string& name, const std::optional<std::string>& value) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    // An empty value removes the variable
    (void)::_wputenv_s(wide(name).c_str(), wide(value.value_or("")).c_str());
}

std::filesystem::path x::app::platform::home(void)
{
    const std::optional<std::filesystem::path> profile = x::app::platform::environment_path("USERPROFILE");

    if (!profile.has_value()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no USERPROFILE folder");
    return *profile;
}

std::filesystem::path x::app::platform::executable(void)
{
    std::wstring path(MAX_PATH, L'\0');

    while (true) {
        const DWORD size = ::GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (size == 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no executable path");
        if (size < path.size()) {path.resize(size); break;} // else truncated
        path.resize(path.size() * 2);
    }
    return std::filesystem::path(path);
}

std::filesystem::path x::app::platform::system_folder(const x::app::platform::Folder folder, const std::string& app)
{
    if (folder == x::app::platform::Folder::Runtime) return std::filesystem::temp_directory_path() / app;

    const std::optional<std::filesystem::path> variable = x::app::platform::environment_path("LOCALAPPDATA");
    const std::filesystem::path local = variable.has_value() ? *variable : x::app::platform::home() / "AppData" / "Local";

    // Config, data and state share one folder, as the applications already do
    if (folder == x::app::platform::Folder::Cache) return local / app / "cache";
    return local / app;
}

void x::app::platform::write_new_file(const std::filesystem::path& file, std::string_view content, const x::app::Access)
{
    // Access: the rights of the user folder
    HANDLE handle = ::CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);

    if (handle == INVALID_HANDLE_VALUE) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, failure(file));

    const bool written = write_all(handle, content) && ::FlushFileBuffers(handle);
    const std::string reason = written ? "" : failure(file);

    (void)::CloseHandle(handle);
    if (!written) {
        (void)::DeleteFileW(file.c_str());
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, reason);
    }
}

void x::app::platform::replace_file(const std::filesystem::path& from, const std::filesystem::path& to)
{
    if (!::MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, failure(to));
}

long long x::app::process_id(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return static_cast<long long>(::GetCurrentProcessId());
}

std::string x::app::host_name(void)
{
    char name[MAX_COMPUTERNAME_LENGTH + 1] = {};
    DWORD size = sizeof(name);

    if (!::GetComputerNameA(name, &size)) return "localhost";
    return name;
}

std::tm x::app::local_time(const std::time_t time)
{
    std::tm result = {};

    (void)::localtime_s(&result, &time);
    return result;
}

void x::app::platform::close_on_exec(const int) {} // only the duplicated handles are inherited

int x::app::platform::null_output(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return ::_open("NUL", _O_RDWR | _O_NOINHERIT);
}

int x::app::platform::memory_input(std::string_view) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return -1; // a pipe holds the input
}

bool x::app::platform::has_exited(const long long pid)
{
    const HANDLE process = ::OpenProcess(SYNCHRONIZE, FALSE, static_cast<DWORD>(pid));

    if (process == nullptr) return true;
    const bool exited = ::WaitForSingleObject(process, 0) == WAIT_OBJECT_0;
    (void)::CloseHandle(process);
    return exited;
}

bool x::app::platform::readable(const int fd, const std::chrono::milliseconds wait)
{
    // A pipe has no wait with a delay: looked at until something is there
    const HANDLE pipe = reinterpret_cast<HANDLE>(::_get_osfhandle(fd));
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + wait;

    while (true) {
        DWORD available = 0;
        if (!::PeekNamedPipe(pipe, nullptr, 0, nullptr, &available, nullptr)) return true; // closed: the read tells it
        if (available > 0) return true;
        if (std::chrono::steady_clock::now() >= end) return false;
        ::Sleep(1);
    }
}

std::intptr_t x::app::platform::lock_file(const std::filesystem::path& file, std::string_view content)
{
    // No write sharing: a second open fails while the first one is held
    HANDLE handle = ::CreateFileW(file.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

    if (handle == INVALID_HANDLE_VALUE) {
        if (::GetLastError() == ERROR_SHARING_VIOLATION) return -1;
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, failure(file));
    }
    if (!::SetEndOfFile(handle) || !write_all(handle, content)) {
        const std::string reason = failure(file);
        (void)::CloseHandle(handle);
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, reason);
    }
    return reinterpret_cast<std::intptr_t>(handle);
}

void x::app::platform::unlock_file(const std::intptr_t handle) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    (void)::CloseHandle(reinterpret_cast<HANDLE>(handle));
}

std::optional<std::filesystem::path> x::app::find_program(std::string_view name)
{
    const wchar_t* path = ::_wgetenv(L"PATH");
    std::wstring_view folders = path == nullptr ? L"" : path;
    std::filesystem::path file(name);

    if (!file.has_extension()) file += ".exe";
    while (!folders.empty()) {
        const std::size_t end = folders.find(L';');
        const std::wstring_view folder = folders.substr(0, end);
        folders.remove_prefix(end == std::wstring_view::npos ? folders.size() : end + 1);
        if (folder.empty()) continue;

        const std::filesystem::path candidate = std::filesystem::path(folder) / file;
        std::error_code error;
        if (std::filesystem::is_regular_file(candidate, error)) return candidate;
    }
    return std::nullopt;
}

bool x::app::platform::open_with_desktop(const std::string& url)
{
    const std::wstring address = std::filesystem::path(std::u8string(url.begin(), url.end())).wstring();

    // Over 32: started
    return reinterpret_cast<std::intptr_t>(::ShellExecuteW(nullptr, L"open", address.c_str(), nullptr, nullptr, SW_SHOWNORMAL)) > 32;
}

bool x::app::notify(const std::string& title, const std::string& text, const std::string& application)
{
    // The script is fixed: the texts reach it through the environment, never as code
    static constexpr std::string_view script = "Add-Type -AssemblyName System.Windows.Forms,System.Drawing;"
        "$i=New-Object System.Windows.Forms.NotifyIcon;$i.Icon=[System.Drawing.SystemIcons]::Information;"
        "if($env:X_NOTIFY_APPLICATION){$i.Text=$env:X_NOTIFY_APPLICATION};$i.Visible=$true;"
        "$i.ShowBalloonTip(5000,$env:X_NOTIFY_TITLE,$env:X_NOTIFY_TEXT,'None');Start-Sleep -Seconds 6;$i.Dispose()";
    x::app::DetachedOptions options;

    options.console = false;
    options.environment = {
        {"X_NOTIFY_TITLE", title.substr(0, 63)},
        {"X_NOTIFY_TEXT", text.empty() ? std::string(" ") : text.substr(0, 255)},
        {"X_NOTIFY_APPLICATION", application.substr(0, 63)},
    };
    try {
        (void)x::app::start_detached("powershell.exe", {"-NoProfile", "-NonInteractive", "-Command", std::string(script)}, options);
    } catch (const utils::exception::IException&) {
        return false;
    }
    return true;
}
