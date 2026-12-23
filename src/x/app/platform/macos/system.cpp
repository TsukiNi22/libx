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
##  Folders of macOS
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include <mach-o/dyld.h>
#include <system_error>
#include <unistd.h>

//----------------------------------------------------------------//
/* FUNCTION */

std::filesystem::path x::app::platform::executable(void)
{
    std::string path(1024, '\0');
    std::uint32_t size = static_cast<std::uint32_t>(path.size());

    // Too small: `size` now holds what is needed
    if (::_NSGetExecutablePath(path.data(), &size) != 0) {
        path.resize(size);
        if (::_NSGetExecutablePath(path.data(), &size) != 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no executable path");
    }
    path.resize(path.find('\0'));

    std::error_code error;
    const std::filesystem::path resolved = std::filesystem::canonical(path, error);
    return error ? std::filesystem::path(path) : resolved;
}

std::filesystem::path x::app::platform::system_folder(const x::app::platform::Folder folder, const std::string& app)
{
    const std::filesystem::path library = x::app::platform::home() / "Library";

    // Config, data and state share one folder
    switch (folder) {
        case x::app::platform::Folder::Config:
        case x::app::platform::Folder::Data:
        case x::app::platform::Folder::State: return library / "Application Support" / app;
        case x::app::platform::Folder::Cache: return library / "Caches" / app;
        case x::app::platform::Folder::Runtime: break;
    }
    // The temporary folder of macOS is already the one of the user
    return std::filesystem::temp_directory_path() / (app + "-" + std::to_string(::getuid()));
}

int x::app::platform::memory_input(std::string_view) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return -1; // a pipe holds the input
}
