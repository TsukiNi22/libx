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
##  @file Autostart.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/service/Autostart.hpp"
#include "x/app/platform/system.hpp"
#include "x/app/service/Service.hpp"
#include <system_error>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static const wchar_t* const RUN_KEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";

// Command line of Windows: CommandLineToArgvW quoting
static std::wstring command_line(const std::vector<std::string>& command)
{
    std::wstring line;

    for (const std::string& word: command) {
        const std::wstring text = std::filesystem::path(std::u8string(word.begin(), word.end())).wstring();
        std::size_t slashes = 0;

        line += line.empty() ? L"\"" : L" \"";
        for (const wchar_t c: text) {
            if (c == L'\\') {++slashes; line += c; continue;}
            if (c == L'"') line.append(slashes + 1, L'\\'); // the backslashes before a quote are doubled
            slashes = 0;
            line += c;
        }
        line.append(slashes, L'\\');
        line += L'"';
    }
    return line;
}

// Shortcut made by the install scripts
static std::filesystem::path shortcut(const std::string& name)
{
    const std::optional<std::filesystem::path> roaming = x::app::platform::environment_path("APPDATA");

    if (!roaming.has_value()) return {};
    return *roaming / "Microsoft" / "Windows" / "Start Menu" / "Programs" / "Startup" / (name + ".lnk");
}

x::app::Autostart::Autostart(std::string name)
: _name{std::move(name)}
{
    x::app::check_name(this->_name);
}

bool x::app::Autostart::enabled(void) const
{
    const std::wstring name = std::filesystem::path(this->_name).wstring();
    std::error_code error;

    if (::RegGetValueW(HKEY_CURRENT_USER, RUN_KEY, name.c_str(), RRF_RT_REG_SZ, nullptr, nullptr, nullptr) == ERROR_SUCCESS) return true;
    return std::filesystem::exists(shortcut(this->_name), error);
}

void x::app::Autostart::enable(const std::vector<std::string>& command, const std::string&) const
{
    const std::wstring name = std::filesystem::path(this->_name).wstring();
    const std::wstring line = command_line(command);

    if (command.empty()) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "autostart without command");
    if (::RegSetKeyValueW(HKEY_CURRENT_USER, RUN_KEY, name.c_str(), REG_SZ, line.c_str(), static_cast<DWORD>((line.size() + 1) * sizeof(wchar_t))) != ERROR_SUCCESS)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "Run key: " + this->_name);
}

void x::app::Autostart::disable(void) const
{
    const std::wstring name = std::filesystem::path(this->_name).wstring();
    const LSTATUS status = ::RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN_KEY, name.c_str());
    std::error_code error;

    if (status != ERROR_SUCCESS && status != ERROR_FILE_NOT_FOUND)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "Run key: " + this->_name);
    (void)std::filesystem::remove(shortcut(this->_name), error);
}
