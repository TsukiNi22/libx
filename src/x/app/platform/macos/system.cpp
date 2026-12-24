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
##  Folders and priorities of macOS
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/app/platform/child.hpp"
#include "x/app/doctor/Doctor.hpp"
#include "x/app/open.hpp"
#include <sys/resource.h>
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

void x::app::platform::lower_priority(void)
{
    (void)::setpriority(PRIO_PROCESS, 0, 19);
    (void)::setpriority(PRIO_DARWIN_PROCESS, 0, PRIO_DARWIN_BG); // the disk too
}

std::vector<std::string> x::app::platform::limit_words(const std::uint64_t, const unsigned)
{
    return {}; // no scope to put a program in
}

int x::app::platform::memory_input(std::string_view) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return -1; // a pipe holds the input
}

bool x::app::platform::open_with_desktop(const std::string& url)
{
    (void)x::app::start_detached("open", {url});
    return true;
}

bool x::app::notify(const std::string& title, const std::string& text, const std::string& application)
{
    const x::app::CommandOptions options = {.timeout = std::chrono::seconds(5), .errors = x::app::ErrorOutput::Dropped, .capture = false};
    // The texts are arguments of the script, never a part of it
    const std::vector<std::string> args = {
        "-e", "on run argv",
        "-e", "display notification (item 2 of argv) with title (item 1 of argv) subtitle (item 3 of argv)",
        "-e", "end run",
        "--", title, text, application,
    };

    return x::app::run_command("osascript", args, options).code == 0;
}
