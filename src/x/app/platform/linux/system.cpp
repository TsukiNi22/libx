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
##  Folders and files in memory of Linux
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include <system_error>
#include <sys/mman.h>
#include <unistd.h>
#include <cerrno>

//----------------------------------------------------------------//
/* FUNCTION */

std::filesystem::path x::app::platform::executable(void)
{
    std::error_code error;
    std::filesystem::path path = std::filesystem::read_symlink("/proc/self/exe", error);

    if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "/proc/self/exe: " + error.message());
    return path;
}

// XDG base folder; a relative value is ignored (XDG specification)
static std::filesystem::path xdg(const std::string& variable, const std::string& fallback)
{
    const std::optional<std::filesystem::path> value = x::app::platform::environment_path(variable);

    if (value.has_value() && value->is_absolute()) return *value;
    return x::app::platform::home() / fallback;
}

std::filesystem::path x::app::platform::system_folder(const x::app::platform::Folder folder, const std::string& app)
{
    switch (folder) {
        case x::app::platform::Folder::Config: return xdg("XDG_CONFIG_HOME", ".config") / app;
        case x::app::platform::Folder::Data:   return xdg("XDG_DATA_HOME", ".local/share") / app;
        case x::app::platform::Folder::State:  return xdg("XDG_STATE_HOME", ".local/state") / app;
        case x::app::platform::Folder::Cache:  return xdg("XDG_CACHE_HOME", ".cache") / app;
        case x::app::platform::Folder::Runtime: break;
    }

    const std::optional<std::filesystem::path> runtime = x::app::platform::environment_path("XDG_RUNTIME_DIR");

    if (runtime.has_value() && runtime->is_absolute()) return *runtime / app;
    return std::filesystem::temp_directory_path() / (app + "-" + std::to_string(::getuid()));
}

int x::app::platform::memory_input(std::string_view content)
{
    const int fd = ::memfd_create("x-input", MFD_CLOEXEC);
    std::size_t done = 0;

    if (fd < 0) return -1;
    while (done < content.size()) {
        const ssize_t written = ::write(fd, content.data() + done, content.size() - done);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) break;
        done += static_cast<std::size_t>(written);
    }
    if (done != content.size() || ::lseek(fd, 0, SEEK_SET) != 0) {
        (void)::close(fd);
        return -1;
    }
    return fd;
}
