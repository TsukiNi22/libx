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
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/app/doctor/Doctor.hpp"
#include <system_error>
#include <sys/file.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstdlib>
#include <cerrno>
#include <pwd.h>

// Failure of a system call on a file, with the reason of errno
_cold static std::string failure(const std::filesystem::path& file)
{
    return file.string() + ": " + std::error_code(errno, std::generic_category()).message();
}

static bool write_all(const int fd, std::string_view content)
{
    while (!content.empty()) {
        const ssize_t written = ::write(fd, content.data(), content.size());
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) return false;
        content.remove_prefix(static_cast<std::size_t>(written));
    }
    return true;
}

std::optional<std::filesystem::path> x::app::platform::environment_path(const std::string& name)
{
    const char* value = std::getenv(name.c_str());

    if (value == nullptr || *value == '\0') return std::nullopt;
    return std::filesystem::path(value);
}

void x::app::platform::set_environment(const std::string& name, const std::optional<std::string>& value)
{
    if (value.has_value()) (void)::setenv(name.c_str(), value->c_str(), 1);
    else (void)::unsetenv(name.c_str());
}

std::filesystem::path x::app::platform::home(void)
{
    const std::optional<std::filesystem::path> variable = x::app::platform::environment_path("HOME");

    if (variable.has_value()) return *variable;

    // No HOME (service, cron): the one of the user database
    const struct passwd* entry = ::getpwuid(::getuid());

    if (entry == nullptr || entry->pw_dir == nullptr) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no home folder");
    return std::filesystem::path(entry->pw_dir);
}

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

void x::app::platform::write_new_file(const std::filesystem::path& file, std::string_view content, const x::app::Access access)
{
    const mode_t mode = access == x::app::Access::Private ? 0600 : 0644;
    const int fd = ::open(file.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, mode);

    if (fd < 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, failure(file));

    const bool written = write_all(fd, content) && ::fsync(fd) == 0;
    const std::string reason = written ? "" : failure(file);

    if (::close(fd) != 0 || !written) {
        (void)::unlink(file.c_str());
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, written ? failure(file) : reason);
    }
}

void x::app::platform::replace_file(const std::filesystem::path& from, const std::filesystem::path& to)
{
    if (::rename(from.c_str(), to.c_str()) != 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, failure(to));
}

long long x::app::platform::process_id(void) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return static_cast<long long>(::getpid());
}

std::string x::app::platform::host_name(void)
{
    char name[256] = {};

    if (::gethostname(name, sizeof(name) - 1) != 0) return "localhost";
    return name;
}

std::tm x::app::platform::local_time(const std::time_t time)
{
    std::tm result = {};

    (void)::localtime_r(&time, &result);
    return result;
}

std::intptr_t x::app::platform::lock_file(const std::filesystem::path& file, std::string_view content)
{
    const int fd = ::open(file.c_str(), O_WRONLY | O_CREAT | O_CLOEXEC, 0600);

    if (fd < 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, failure(file));

    if (::flock(fd, LOCK_EX | LOCK_NB) != 0) {
        const bool held = errno == EWOULDBLOCK;
        const std::string reason = held ? "" : failure(file);
        (void)::close(fd);
        if (held) return -1;
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, reason);
    }
    if (::ftruncate(fd, 0) != 0 || !write_all(fd, content)) {
        const std::string reason = failure(file);
        (void)::close(fd);
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, reason);
    }
    return fd;
}

void x::app::platform::unlock_file(const std::intptr_t handle) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    (void)::close(static_cast<int>(handle)); // closing releases the lock
}

std::optional<std::filesystem::path> x::app::find_program(std::string_view name)
{
    const char* path = std::getenv("PATH");
    std::string_view folders = path == nullptr ? "" : path;

    while (!folders.empty()) {
        const std::size_t end = folders.find(':');
        const std::string_view folder = folders.substr(0, end);
        folders.remove_prefix(end == std::string_view::npos ? folders.size() : end + 1);
        if (folder.empty()) continue;

        const std::filesystem::path candidate = std::filesystem::path(folder) / name;
        std::error_code error;
        if (std::filesystem::is_regular_file(candidate, error) && ::access(candidate.c_str(), X_OK) == 0) return candidate;
    }
    return std::nullopt;
}
