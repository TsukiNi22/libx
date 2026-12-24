/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file installed.cpp

File Description:
##  The uninstall entry a setup.exe wrote in the registry
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/suite/installed.hpp"
#include "x/suite/text.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <array>

//----------------------------------------------------------------//
/* DEFINE */

#define VALUE_SIZE 4096 // characters of a path or a version, longer: as if absent

static constexpr const wchar_t* UNINSTALL = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\";

//----------------------------------------------------------------//
/* TOOLS */

static std::wstring value_of(const HKEY key, const wchar_t* name)
{
    std::array<wchar_t, VALUE_SIZE> buffer = {};
    DWORD size = static_cast<DWORD>(sizeof(buffer));

    if (::RegGetValueW(key, nullptr, name, RRF_RT_REG_SZ, nullptr, buffer.data(), &size) != ERROR_SUCCESS) return {};
    return buffer.data();
}

static std::string narrow(const std::wstring& text)
{
    const int size = ::WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(size > 0 ? size : 0), '\0');

    if (size > 0) (void)::WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), size, nullptr, nullptr);
    return result;
}

// The folder of the Start menu of the application, under the profile named by `variable`
static std::filesystem::path menu_of(const wchar_t* variable, const std::wstring& name)
{
    std::array<wchar_t, VALUE_SIZE> buffer = {};
    const DWORD size = ::GetEnvironmentVariableW(variable, buffer.data(), VALUE_SIZE);
    std::error_code error;

    if (size == 0 || size >= VALUE_SIZE) return {};

    const std::filesystem::path folder = std::filesystem::path(buffer.data()) / L"Microsoft\\Windows\\Start Menu\\Programs" / name;
    return std::filesystem::is_directory(folder, error) ? folder : std::filesystem::path();
}

//----------------------------------------------------------------//
/* FUNCTION */

std::optional<x::suite::InstalledApp> x::suite::installed_app(std::string_view name)
{
    // A name of a folder: nothing that goes to another key or another directory
    if (!x::suite::is_file_name(name)) return std::nullopt;

    const std::wstring wide = std::filesystem::path(std::u8string(name.begin(), name.end())).wstring();
    const std::wstring path = UNINSTALL + wide;

    for (const HKEY root: {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER}) {
        const bool machine = root == HKEY_LOCAL_MACHINE;
        HKEY key = nullptr;

        if (::RegOpenKeyExW(root, path.c_str(), 0, KEY_QUERY_VALUE | (machine ? KEY_WOW64_64KEY : 0), &key) != ERROR_SUCCESS) continue;

        const std::wstring folder = value_of(key, L"InstallLocation");
        const std::wstring version = value_of(key, L"DisplayVersion");
        (void)::RegCloseKey(key);
        if (folder.empty()) continue;
        return x::suite::InstalledApp{narrow(version), folder, menu_of(machine ? L"ProgramData" : L"APPDATA", wide)};
    }
    return std::nullopt;
}
