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
##  Programs started (run, left on their own, ordered), and the interrupts of an attached one
\**************************************************************/

#define _Attribute
#define _Exception
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/app/platform/child.hpp"
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <cstring>
#include <cerrno>
#include <array>

extern char** environ;

//----------------------------------------------------------------//
/* DEFINE */
#ifdef SOCK_CLOEXEC
    #define X_CLOSED_AT_EXEC SOCK_CLOEXEC
#else
    #define X_CLOSED_AT_EXEC 0 // macOS: said after, by fcntl()
#endif

//----------------------------------------------------------------//
/* STRUCT */

// What the forked child needs, all made before the fork
struct Prepared {
    const char* path = nullptr;
    char* const* argv = nullptr;
    char* const* script = nullptr; // for a script without its "#!" line, run by /bin/sh as execvp does
    char* const* envp = nullptr;
    const char* folder = nullptr; // nullptr: the one of the caller
    std::array<int, 3> streams = {-1, -1, -1};
    std::array<int, 2> channel = {-1, -1}; // given as 3 and 4, both above 4 here
    int report = -1; // errno of a folder not entered, closed by exec
    bool tree = false;
    bool background = false;
};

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

/* ------------------------------- programs run ------------------------------- */

// Only async signal safe calls from here: the caller may have threads
[[noreturn]] static void run_child(const Prepared& prepared)
{
    std::array<int, 3> streams = prepared.streams;

    if (prepared.tree) (void)::setpgid(0, 0);
    // A stream given among 0, 1 and 2 would be overwritten by the one set before it
    for (int target = 0; target < 3; ++target)
        if (streams[target] >= 0 && streams[target] < 3 && streams[target] != target) streams[target] = ::fcntl(streams[target], F_DUPFD_CLOEXEC, 3);
    for (int target = 0; target < 3; ++target) {
        if (streams[target] == target) (void)::fcntl(target, F_SETFD, 0);
        else if (streams[target] >= 0 && ::dup2(streams[target], target) < 0) ::_exit(127); // xstyle: ignore LU-SYSCALL (in the forked child)
    }
    for (int end = 0; end < 2; ++end)
        if (prepared.channel[end] >= 0 && ::dup2(prepared.channel[end], 3 + end) < 0) ::_exit(127); // xstyle: ignore LU-SYSCALL (same)
    if (prepared.folder != nullptr && ::chdir(prepared.folder) != 0) {
        const int reason = errno;
        (void)!::write(prepared.report, &reason, sizeof(reason));
        ::_exit(127);
    }
    if (prepared.background) x::app::platform::lower_priority();
    (void)::execve(prepared.path, prepared.argv, prepared.envp);
    if (errno == ENOEXEC) (void)::execve("/bin/sh", prepared.script, prepared.envp);
    ::_exit(127); // the code of a program that could not be run
}

// The errno the child wrote before its exec, 0: none
static int reported(const int from)
{
    int reason = 0;
    ssize_t count = -1;

    do
        count = ::read(from, &reason, sizeof(reason));
    while (count < 0 && errno == EINTR);
    return count == static_cast<ssize_t>(sizeof(reason)) ? reason : 0;
}

x::app::platform::Child x::app::platform::start_child(const std::string& path, const std::vector<std::string>& args, const std::array<int, 3>& streams, const x::app::CommandOptions& options, const std::array<int, 2>& channel)
{
    const bool limited = options.memoryMax > 0 || options.cpuShare > 0;
    std::vector<std::string> words = limited ? x::app::platform::limit_words(options.memoryMax, options.cpuShare) : std::vector<std::string>();
    words.push_back(path);
    words.insert(words.end(), args.begin(), args.end());
    std::vector<std::string> script = {"/bin/sh"};
    script.insert(script.end(), words.begin(), words.end());
    std::vector<std::string> variables = options.environment.empty() ? std::vector<std::string>() : environment_of(options.environment);
    const std::vector<char*> argv = pointers(words);
    const std::vector<char*> shell = pointers(script);
    const std::vector<char*> envp = pointers(variables);
    const std::string folder = options.folder.string();
    std::array<int, 2> ends = {-1, -1};
    x::app::platform::Child child;

    child.tree = options.tree || limited;
    if (::pipe(ends.data()) != 0) // xstyle: ignore LU-SYSCALL (opens the ends, libutils only holds them)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "No pipe");

    const int report = ::fcntl(ends[1], F_DUPFD_CLOEXEC, 5); // never one of the standard streams nor of the channel
    (void)::close(ends[1]);
    (void)::fcntl(ends[0], F_SETFD, FD_CLOEXEC);

    const Prepared prepared = {.path = words.front().c_str(), .argv = argv.data(), .script = shell.data(),
        .envp = options.environment.empty() ? environ : envp.data(), .folder = folder.empty() ? nullptr : folder.c_str(),
        .streams = streams, .channel = channel, .report = report, .tree = child.tree, .background = options.background};
    const pid_t pid = report < 0 ? -1 : ::fork(); // xstyle: ignore LU-SYSCALL (utils::encapsulation::Process has no folder, environment or group)

    if (pid == 0) run_child(prepared);
    (void)::close(report);
    if (pid > 0 && child.tree) (void)::setpgid(pid, pid); // on both sides: set whoever runs first

    const int reason = pid > 0 ? reported(ends[0]) : errno;
    (void)::close(ends[0]);
    if (pid <= 0 || reason != 0) {
        if (pid > 0) (void)::waitpid(pid, nullptr, 0);
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process,
            "Cannot start " + path + (folder.empty() ? "" : " in " + folder) + ": " + std::strerror(reason));
    }
    child.pid = static_cast<long long>(pid);
    return child;
}

// One way: [0] kept here, [1] for the program, above 4 so that giving it as 3 or 4 overwrites nothing
static std::array<int, 2> channel_way(void)
{
    std::array<int, 2> ends = {-1, -1};

    // Sockets, not pipes: written without the signal of a closed one
    if (::socketpair(AF_UNIX, SOCK_STREAM | X_CLOSED_AT_EXEC, 0, ends.data()) != 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "No channel");
    (void)::fcntl(ends[0], F_SETFD, FD_CLOEXEC);

    const int theirs = ::fcntl(ends[1], F_DUPFD_CLOEXEC, 5);
    (void)::close(ends[1]);
    if (theirs < 0) {
        (void)::close(ends[0]);
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "No channel");
    }
    #ifdef SO_NOSIGPIPE
        const int on = 1;
        (void)::setsockopt(ends[0], SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof(on));
    #endif
    return {ends[0], theirs};
}

x::app::platform::ChannelEnds x::app::platform::new_channel(void)
{
    x::app::platform::ChannelEnds ends;
    const std::array<int, 2> to = channel_way(); // written here, read by the program

    ends.ours.setWrite(to[0]);
    ends.theirs.setRead(to[1]);

    const std::array<int, 2> from = channel_way();

    ends.ours.setRead(from[0]);
    ends.theirs.setWrite(from[1]);
    return ends;
}

bool x::app::platform::channel_write(const int fd, std::string_view bytes)
{
    #ifdef MSG_NOSIGNAL
        constexpr int flags = MSG_NOSIGNAL;
    #else
        constexpr int flags = 0; // SO_NOSIGPIPE set on the socket
    #endif

    while (!bytes.empty()) {
        const ssize_t size = ::send(fd, bytes.data(), bytes.size(), flags);
        if (size < 0 && errno == EINTR) continue;
        if (size <= 0) return false;
        bytes.remove_prefix(static_cast<std::size_t>(size));
    }
    return true;
}

utils::encapsulation::Status x::app::platform::wait_child(x::app::platform::Child& child)
{
    utils::encapsulation::Status result;
    int status = 0;

    while (::waitpid(static_cast<pid_t>(child.pid), &status, 0) < 0) {
        if (errno == EINTR) continue;
        throw utils::exception::ErrorException(utils::exception::InternalCode::Waitpid, std::strerror(errno));
    }
    if (WIFEXITED(status)) {
        result.exited = true;
        result.code = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        result.sig = WTERMSIG(status);
    } else {
        result.unknown = true;
    }
    return result;
}

void x::app::platform::kill_child(x::app::platform::Child& child)
{
    const pid_t pid = static_cast<pid_t>(child.pid);

    if (pid <= 0) return; // -1 would reach every process
    (void)::kill(pid, SIGKILL);
    while (::waitpid(pid, nullptr, 0) < 0 && errno == EINTR);
}

void x::app::platform::release_child(x::app::platform::Child&) {} // nothing is held beside the group

// The signal of an order
static int signal_of(const x::app::platform::Order order)
{
    switch (order) {
        case x::app::platform::Order::Ask:    return SIGTERM;
        case x::app::platform::Order::Kill:   return SIGKILL;
        case x::app::platform::Order::Pause:  return SIGSTOP;
        case x::app::platform::Order::Resume: return SIGCONT;
    }
    return 0;
}

bool x::app::platform::order_group(const x::app::platform::Child& child, const x::app::platform::Order order)
{
    if (!child.tree || child.pid <= 1) return false;
    return ::killpg(static_cast<pid_t>(child.pid), signal_of(order)) == 0;
}

bool x::app::platform::order_process(const long long pid, const x::app::platform::Order order)
{
    if (pid <= 1 || ::kill(static_cast<pid_t>(pid), signal_of(order)) != 0) return false; // never every process, nor init
    if (order == x::app::platform::Order::Ask) (void)::kill(static_cast<pid_t>(pid), SIGCONT); // a frozen one reads it
    return true;
}
