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
#include "x/app/platform/system.hpp"
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <cstring>
#include <cerrno>
#include <array>

extern char** environ;

//----------------------------------------------------------------//
/* FUNCTION */

static void ignored(const int) { /* Nothing: caught, so the program run gets the default back */ }

void x::app::platform::hold_interrupts(const bool held)
{
    static struct sigaction interrupt = {};
    static struct sigaction quit = {};

    if (held) {
        struct sigaction action = {};
        action.sa_handler = ignored;
        action.sa_flags = SA_RESTART;
        (void)::sigaction(SIGINT, &action, &interrupt);
        (void)::sigaction(SIGQUIT, &action, &quit);
        return;
    }
    (void)::sigaction(SIGINT, &interrupt, nullptr);
    (void)::sigaction(SIGQUIT, &quit, nullptr);
}

// The variables of the caller, those of `changed` over them
static std::vector<std::string> environment_of(const std::map<std::string, std::string>& changed)
{
    std::vector<std::string> variables;

    for (char** variable = environ; variable != nullptr && *variable != nullptr; ++variable) {
        const std::string_view text = *variable;
        if (!changed.contains(std::string(text.substr(0, text.find('='))))) variables.emplace_back(text);
    }
    for (const auto &[name, value]: changed)
        variables.push_back(name + "=" + value);
    return variables;
}

static std::vector<char*> pointers(std::vector<std::string>& words)
{
    std::vector<char*> result;

    for (std::string& word: words)
        result.push_back(word.data());
    result.push_back(nullptr);
    return result;
}

// Only async signal safe calls from here: the caller may have threads
[[noreturn]] static void run_alone(const char* path, char* const* argv, char* const* envp, const char* folder, const int report)
{
    struct sigaction action = {};
    sigset_t none;

    action.sa_handler = SIG_DFL;
    for (const int number: {SIGINT, SIGQUIT, SIGTERM, SIGHUP, SIGPIPE, SIGCHLD})
        (void)::sigaction(number, &action, nullptr);
    (void)::sigemptyset(&none);
    (void)::sigprocmask(SIG_SETMASK, &none, nullptr);

    const int null = ::open("/dev/null", O_RDWR);
    if (null >= 0 && (folder == nullptr || ::chdir(folder) == 0)) {
        for (int stream = 0; stream < 3; ++stream)
            (void)::dup2(null, stream); // xstyle: ignore LU-SYSCALL (in the forked child)
        if (null > 2) (void)::close(null);
        #ifdef CLOSE_RANGE_CLOEXEC
            (void)::close_range(3, ~0U, CLOSE_RANGE_CLOEXEC); // no socket or file of the caller held open
        #endif
        (void)::execve(path, argv, envp);
    }
    const int reason = errno;
    (void)!::write(report, &reason, sizeof(reason));
    ::_exit(127);
}

// The pid of the program and, when it could not run, its errno: they come in any order, told apart by their size
static long long started_pid(const int from)
{
    std::array<char, sizeof(long long) + sizeof(int)> received = {};
    std::size_t size = 0;
    long long pid = -1;

    while (size < received.size()) {
        const ssize_t count = ::read(from, received.data() + size, received.size() - size);
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) break;
        size += static_cast<std::size_t>(count);
    }
    if (size == sizeof(pid)) std::memcpy(&pid, received.data(), sizeof(pid));
    return pid;
}

long long x::app::platform::detach(const std::string& path, const std::vector<std::string>& args, const x::app::DetachedOptions& options)
{
    std::vector<std::string> words = {path};
    words.insert(words.end(), args.begin(), args.end());
    std::vector<std::string> variables = environment_of(options.environment);
    const std::vector<char*> argv = pointers(words);
    const std::vector<char*> envp = pointers(variables);
    const std::string folder = options.folder.string();
    std::array<int, 2> ends = {-1, -1};
    long long pid = -1;

    if (::pipe(ends.data()) == 0) { // xstyle: ignore LU-SYSCALL (opens the ends, libutils only holds them)
        const int report = ::fcntl(ends[1], F_DUPFD_CLOEXEC, 3); // never one of the standard streams, closed by exec
        (void)::close(ends[1]);
        (void)::fcntl(ends[0], F_SETFD, FD_CLOEXEC);
        // Twice: the program is adopted by the system, never a child of the caller
        const pid_t first = report < 0 ? -1 : ::fork(); // xstyle: ignore LU-SYSCALL (utils::encapsulation::Process kills its child)
        if (first == 0) {
            (void)::setsid();
            const long long second = ::fork(); // xstyle: ignore LU-SYSCALL (same)
            if (second == 0) run_alone(path.c_str(), argv.data(), envp.data(), folder.empty() ? nullptr : folder.c_str(), report);
            (void)!::write(report, &second, sizeof(second));
            ::_exit(0);
        }
        (void)::close(report);
        if (first > 0) {
            int status = 0;
            while (::waitpid(first, &status, 0) < 0 && errno == EINTR);
            pid = started_pid(ends[0]);
        }
        (void)::close(ends[0]);
    }
    if (pid <= 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "Cannot start " + path + " (not executable, or no folder " + folder + ")");
    return pid;
}
