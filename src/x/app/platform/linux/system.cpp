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
##  Folders, files in memory, priorities and limits of Linux
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/app/platform/child.hpp"
#include "x/app/doctor/Doctor.hpp"
#include "x/app/open.hpp"
#include <sys/resource.h>
#include <sys/syscall.h>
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

void x::app::platform::lower_priority(void)
{
    (void)::setpriority(PRIO_PROCESS, 0, 19);
    // ioprio_set has no function of the C library: the process (1), in the idle class (3)
    (void)::syscall(SYS_ioprio_set, 1, 0, 3 << 13);
}

// The words of "systemd-run" in front of a program: it becomes the program, in a scope of the user's systemd
static std::vector<std::string> scope_words(void)
{
    const std::optional<std::filesystem::path> program = x::app::find_program("systemd-run");

    if (!program.has_value()) return {};
    // Since systemd 254 variables of the arguments can be expanded: refused, older versions don't know the option
    for (const std::string_view expansion: {"--expand-environment=no", ""}) {
        std::vector<std::string> words = {std::filesystem::absolute(*program).string(), "--user", "--scope", "--quiet", "--collect"};
        if (!expansion.empty()) words.emplace_back(expansion);

        std::vector<std::string> args(words.begin() + 1, words.end());
        args.insert(args.end(), {"--", "true"});
        if (x::app::run_command(words.front(), args, {.timeout = std::chrono::seconds(5), .errors = x::app::ErrorOutput::Dropped}).code == 0) return words;
    }
    return {};
}

std::vector<std::string> x::app::platform::limit_words(const std::uint64_t memoryMax, const unsigned cpuShare)
{
    static const std::vector<std::string> scope = scope_words(); // looked at once: the same for the whole session
    std::vector<std::string> words = scope;

    if (words.empty()) return words;
    // No swap: the limit would only move the memory there
    if (memoryMax > 0) words.insert(words.end(), {"--property=MemoryMax=" + std::to_string(memoryMax), "--property=MemorySwapMax=0"});
    if (cpuShare > 0) words.push_back("--property=CPUQuota=" + std::to_string(cpuShare) + "%");
    words.push_back("--");
    return words;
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

bool x::app::platform::open_with_desktop(const std::string& url)
{
    if (!x::app::find_program("xdg-open").has_value()) return false;
    (void)x::app::start_detached("xdg-open", {url});
    return true;
}

bool x::app::notify(const std::string& title, const std::string& text, const std::string& application)
{
    const x::app::CommandOptions options = {.timeout = std::chrono::seconds(5), .errors = x::app::ErrorOutput::Dropped, .capture = false};
    std::vector<std::string> args;
    std::string body; // the servers read some markup in it: none of the text is one

    for (const char c: text) {
        if (c == '&') body += "&amp;";
        else if (c == '<') body += "&lt;";
        else if (c == '>') body += "&gt;";
        else body += c;
    }
    if (!application.empty()) args.push_back("--app-name=" + application);
    args.insert(args.end(), {"--", title, body});
    return x::app::run_command("notify-send", args, options).code == 0;
}
