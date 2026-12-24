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
##  @file privilege.cpp

File Description:
##  Elevation of Windows (UAC)
\**************************************************************/

// xstyle: ignore-next 1 CPP-INCLUDE-ORDER (windows.h first)
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/windows/command_line.hpp"
#include "x/app/platform/privilege.hpp"
#include "x/app/platform/child.hpp"
#include <filesystem>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

bool x::app::platform::elevated(void)
{
    TOKEN_ELEVATION elevation{};
    HANDLE token = nullptr;
    DWORD size = 0;

    if (!::OpenProcessToken(::GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
    const bool known = ::GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size) != 0;
    ::CloseHandle(token);
    return known && elevation.TokenIsElevated != 0;
}

std::optional<x::app::Elevation> x::app::platform::elevation(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return x::app::platform::elevated() ? x::app::Elevation::None : x::app::Elevation::Uac;
}

// No owner nor mode bits to check: a path given is refused rather than trusted
std::filesystem::path x::app::platform::trusted_program(const std::filesystem::path& program) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "cannot be checked here: " + program.string());
}

// UAC gives no output of the program it starts
x::app::PrivilegedResult x::app::platform::run_uac(const std::vector<std::string>& command)
{
    const std::wstring program = std::filesystem::path(std::u8string(command.front().begin(), command.front().end())).wstring();
    const std::wstring arguments = x::app::platform::command_line({command.begin() + 1, command.end()});
    x::app::PrivilegedResult result;
    SHELLEXECUTEINFOW info{};
    DWORD code = 0;

    // cmd.exe would read the arguments of a script as commands, as administrator
    if (x::app::platform::cmd_script(command.front()))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "A script of cmd.exe is not elevated: " + command.front());
    info.cbSize = sizeof(info);
    info.fMask = SEE_MASK_NOCLOSEPROCESS;
    info.lpVerb = L"runas";
    info.lpFile = program.c_str();
    info.lpParameters = arguments.c_str();
    info.nShow = SW_HIDE;
    if (!::ShellExecuteExW(&info)) {
        result.refused = ::GetLastError() == ERROR_CANCELLED;
        return result;
    }
    (void)::WaitForSingleObject(info.hProcess, INFINITE);
    if (::GetExitCodeProcess(info.hProcess, &code)) result.code = static_cast<int>(code);
    ::CloseHandle(info.hProcess);
    return result;
}
