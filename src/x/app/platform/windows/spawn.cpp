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
##  Programs left running on their own, and the interrupts of an attached one
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/windows/command_line.hpp"
#include "x/app/platform/system.hpp"
#include <algorithm>
#include <windows.h>
#include <cwctype>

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
