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
##  @file Pty.cpp

File Description:
##  Pseudo terminal and its process (Linux)
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/doctor/Doctor.hpp"
#include "x/term/pty/options.hpp"
#include "x/term/pty/Pty.hpp"
#include <linux/close_range.h>
#include <condition_variable>
#include <sys/eventfd.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <filesystem>
#include <algorithm>
#include <termios.h>
#include <charconv>
#include <unistd.h>
#include <csignal>
#include <cstdlib>
#include <fcntl.h>
#include <cstring>
#include <thread>
#include <cerrno>
#include <poll.h>
#include <array>
#include <mutex>
#include <pty.h>

static constexpr std::chrono::milliseconds KILL_DELAY{1500}; // between the hang up and the kill
static constexpr std::size_t PENDING_LIMIT = 16U * 1024U * 1024U; // input a process never reads
static constexpr std::size_t LINE_KEPT = 4000; // under the 4095 bytes a terminal keeps of a line in canonical mode
static constexpr std::chrono::milliseconds DRAIN_STEP{50};

struct x::term::Pty::State {
    int master = -1;
    int wake = -1; // eventfd: something to write while read() waits
    pid_t pid = -1; // also the session of its children
    std::string pending; // input not yet taken by the process
    std::size_t lost = 0; // bytes of input which never will be
    std::size_t line = 0; // bytes of the line being written, in canonical mode
    std::optional<int> exit;
    std::mutex mutex;
    std::condition_variable_any ended;
    std::jthread killer;
};

// Every process of the session of the terminal: the program and what it started
static void signal_session_(const pid_t session, const int signal)
{
    std::error_code error;

    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator("/proc", error)) {
        const std::string name = entry.path().filename().string();
        pid_t pid = 0;
        const std::from_chars_result result = std::from_chars(name.data(), name.data() + name.size(), pid);

        if (result.ec != std::errc() || result.ptr != name.data() + name.size() || pid <= 1) continue;
        if (::getsid(pid) == session) ::kill(pid, signal);
    }
}

// The caller holds the mutex
static void reap_(x::term::Pty::State& state)
{
    int status = 0;

    if (state.pid <= 0 || state.exit) return;
    if (::waitpid(state.pid, &status, WNOHANG) != state.pid) return;
    state.exit = WIFSIGNALED(status) ? 128 + WTERMSIG(status) : WEXITSTATUS(status);
    state.ended.notify_all();
}

// The caller holds the mutex: what the terminal accepts now
static void flush_(x::term::Pty::State& state)
{
    while (!state.pending.empty()) {
        const ssize_t written = ::write(state.master, state.pending.data(), state.pending.size());

        if (written > 0) state.pending.erase(0, static_cast<std::size_t>(written));
        else if (written < 0 && errno == EINTR) continue;
        else {
            if (written < 0 && errno != EAGAIN) { // nobody left to read
                state.lost += state.pending.size();
                state.pending.clear();
            }
            return;
        }
    }
}

// The character ends the line the terminal holds, or edits it: its length is no longer known
_nodiscard static bool ends_line_(const unsigned char c, const struct termios& mode)
{
    if (c == '\n' || (c == '\r' && (mode.c_iflag & ICRNL) != 0)) return true;
    for (const int name: {VEOL, VEOL2, VEOF, VERASE, VKILL, VWERASE, VINTR, VQUIT, VSUSP}) {
        if (mode.c_cc[name] != _POSIX_VDISABLE && mode.c_cc[name] == c) return true;
    }
    return false;
}

// The caller holds the mutex. In canonical mode the kernel drops what passes 4095 bytes of a line: the end of file
// character, in the middle of one, gives what the terminal holds to the reader and loses nothing
static void queue_(x::term::Pty::State& state, std::string_view bytes)
{
    struct termios mode = {};

    if (::tcgetattr(state.master, &mode) != 0 || (mode.c_lflag & ICANON) == 0 || mode.c_cc[VEOF] == _POSIX_VDISABLE) {
        state.line = 0;
        state.pending += bytes;
        return;
    }
    for (const char byte: bytes) {
        const unsigned char c = static_cast<unsigned char>(byte);

        // Never inside a UTF-8 character
        if (state.line >= LINE_KEPT && (c & 0xC0U) != 0x80U) {
            state.pending += static_cast<char>(mode.c_cc[VEOF]);
            state.line = 0;
        }
        state.pending += byte;
        state.line = ends_line_(c, mode) ? 0 : state.line + 1;
    }
}

static struct winsize winsize_(const x::term::Size size)
{
    const x::term::Size clamped = x::term::platform::clamp_size(size);
    struct winsize window = {};

    window.ws_col = static_cast<unsigned short>(clamped.cols);
    window.ws_row = static_cast<unsigned short>(clamped.rows);
    return window;
}

// The file to run, checked here: after the fork an error is only an exit code
static std::string program_path_(const std::string& program, const std::filesystem::path& folder)
{
    if (program.find('/') == std::string::npos) {
        const std::optional<std::filesystem::path> found = x::app::find_program(program);

        if (!found) throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "program not found: " + program);
        return found->string();
    }
    const std::filesystem::path file = std::filesystem::path(program).is_absolute() || folder.empty() ? std::filesystem::path(program) : folder / program;
    if (::access(file.c_str(), X_OK) != 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "program not executable: " + program);
    return program;
}

// Pointers on the strings, ended by nullptr, as execve() wants them
static std::vector<char*> pointers_(std::vector<std::string>& values)
{
    std::vector<char*> out;

    for (std::string& value: values)
        out.push_back(value.data());
    out.push_back(nullptr);
    return out;
}

// In the child: only what is safe between a fork and an exec
_noreturn static void child_(const char* path, char* const* argv, char* const* environment, const char* folder, const int report)
{
    sigset_t none;

    ::sigemptyset(&none);
    ::sigprocmask(SIG_SETMASK, &none, nullptr);
    for (const int signal: {SIGHUP, SIGINT, SIGQUIT, SIGPIPE, SIGTERM, SIGCHLD, SIGTSTP, SIGTTIN, SIGTTOU, SIGWINCH})
        (void)::signal(signal, SIG_DFL);
    (void)::close_range(3, ~0U, CLOSE_RANGE_CLOEXEC); // nothing of this process goes to the program
    if (folder == nullptr || ::chdir(folder) == 0) ::execve(path, argv, environment);

    const int error = errno;
    (void)!::write(report, &error, sizeof(error));
    ::_exit(127);
}

bool x::term::Pty::available(void) // xstyle: ignore CPP-SINGLE-STATEMENT (needs the system headers)
{
    return ::access("/dev/ptmx", R_OK | W_OK) == 0;
}

std::string x::term::default_shell(void)
{
    const char* shell = std::getenv("SHELL");

    return shell != nullptr && *shell != '\0' && ::access(shell, X_OK) == 0 ? shell : "/bin/sh";
}

x::term::Pty::Pty()
: _state{std::make_unique<x::term::Pty::State>()}
{
    /* Nothing */
}

x::term::Pty::~Pty()
{
    x::term::Pty::State& state = *this->_state;

    state.killer = {};
    if (state.pid > 0) {
        signal_session_(state.pid, SIGKILL);
        if (!state.exit) {
            (void)::kill(state.pid, SIGKILL);
            while (::waitpid(state.pid, nullptr, 0) < 0 && errno == EINTR);
        }
    }
    if (state.master >= 0) ::close(state.master);
    if (state.wake >= 0) ::close(state.wake);
}

void x::term::Pty::start(const x::term::PtyOptions& options)
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);

    if (state.pid > 0) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "terminal already started");
    std::error_code error;
    if (!options.folder.empty() && !std::filesystem::is_directory(options.folder, error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "no such folder: " + options.folder.string());

    // Everything is prepared before the fork
    const std::string program = options.program.empty() ? x::term::default_shell() : options.program;
    const std::string path = program_path_(program, options.folder);
    const std::string folder = options.folder.string();
    std::vector<std::string> arguments{options.login ? "-" + std::filesystem::path(program).filename().string() : program};
    arguments.insert(arguments.end(), options.arguments.begin(), options.arguments.end());

    std::vector<std::string> current;
    for (char** entry = ::environ; *entry != nullptr; ++entry)
        current.emplace_back(*entry);
    std::vector<std::string> variables;
    for (const auto &[name, value]: x::term::platform::child_environment(current, options))
        variables.push_back(name + "=" + value);

    const std::vector<char*> argv = pointers_(arguments);
    const std::vector<char*> environment = pointers_(variables);
    struct winsize window = winsize_(options.size);
    int report[2] = {-1, -1};

    if (::pipe2(report, O_CLOEXEC) != 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Pipe, std::strerror(errno)); // xstyle: ignore LU-SYSCALL - needs O_CLOEXEC / O_NONBLOCK at creation
    const pid_t pid = ::forkpty(&state.master, nullptr, nullptr, &window);
    if (pid == 0) child_(path.c_str(), argv.data(), environment.data(), folder.empty() ? nullptr : folder.c_str(), report[1]);
    ::close(report[1]);
    if (pid < 0) {
        ::close(report[0]);
        state.master = -1;
        throw utils::exception::ErrorException(utils::exception::InternalCode::Fork, std::strerror(errno));
    }

    // Closed by the exec: something to read means it failed
    int failure = 0;
    ssize_t size = 0;
    while ((size = ::read(report[0], &failure, sizeof(failure))) < 0 && errno == EINTR);
    ::close(report[0]);
    if (size > 0) {
        while (::waitpid(pid, nullptr, 0) < 0 && errno == EINTR);
        ::close(state.master);
        state.master = -1;
        throw utils::exception::ErrorException(utils::exception::InternalCode::Process, program + ": " + std::strerror(failure));
    }

    state.pid = pid;
    state.wake = ::eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    (void)::fcntl(state.master, F_SETFD, FD_CLOEXEC);
    (void)::fcntl(state.master, F_SETFL, ::fcntl(state.master, F_GETFL) | O_NONBLOCK);
}

std::size_t x::term::Pty::read(std::span<char> out, const std::chrono::milliseconds timeout)
{
    x::term::Pty::State& state = *this->_state;
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;

    if (state.master < 0) return x::term::IPty::CLOSED;
    while (true) {
        short events = POLLIN;
        {
            const std::lock_guard lock(state.mutex);
            flush_(state);
            if (!state.pending.empty()) events |= POLLOUT;
        }
        const std::chrono::milliseconds left = std::chrono::ceil<std::chrono::milliseconds>(end - std::chrono::steady_clock::now());
        struct pollfd files[2] = {{state.master, events, 0}, {state.wake, POLLIN, 0}};
        const int ready = ::poll(files, 2, static_cast<int>(std::max<std::int64_t>(left.count(), 0)));

        if (ready < 0 && errno != EINTR) return x::term::IPty::CLOSED;
        if ((files[1].revents & POLLIN) != 0) {
            std::uint64_t count = 0;
            (void)!::read(state.wake, &count, sizeof(count));
        }
        if ((files[0].revents & (POLLIN | POLLHUP | POLLERR)) != 0) {
            const ssize_t size = ::read(state.master, out.data(), out.size());

            if (size > 0) return static_cast<std::size_t>(size);
            if (size == 0 || (errno != EAGAIN && errno != EINTR)) { // EIO: no process holds the terminal
                const std::lock_guard lock(state.mutex);
                reap_(state);
                return x::term::IPty::CLOSED;
            }
        }
        if (std::chrono::steady_clock::now() >= end) break; // exit of the loop: nothing came in time
    }

    // The program ended and everything was read, even if something it left still holds the terminal
    const std::lock_guard lock(state.mutex);
    reap_(state);
    if (!state.exit) return 0;
    struct pollfd file = {state.master, POLLIN, 0};
    return ::poll(&file, 1, 0) > 0 && (file.revents & POLLIN) != 0 ? 0 : x::term::IPty::CLOSED;
}

void x::term::Pty::write(std::string_view bytes)
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);

    if (state.master < 0 || state.exit) {
        state.lost += bytes.size();
        return;
    }
    if (state.pending.size() + bytes.size() > PENDING_LIMIT)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "the process does not read its input");
    queue_(state, bytes);
    flush_(state);
    if (!state.pending.empty()) {
        const std::uint64_t one = 1;
        (void)!::write(state.wake, &one, sizeof(one));
    }
}

bool x::term::Pty::drain(const std::chrono::milliseconds timeout)
{
    x::term::Pty::State& state = *this->_state;
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;

    while (true) {
        {
            const std::lock_guard lock(state.mutex);

            if (state.master >= 0) flush_(state);
            if (state.pending.empty()) return state.lost == 0;
            if (state.master < 0 || state.exit) return false;
        }
        const std::chrono::milliseconds left = std::chrono::ceil<std::chrono::milliseconds>(end - std::chrono::steady_clock::now());

        if (left.count() <= 0) return false;
        struct pollfd file = {state.master, POLLOUT, 0};

        (void)::poll(&file, 1, static_cast<int>(std::min(left, DRAIN_STEP).count()));
    }
}

std::size_t x::term::Pty::queued(void) const
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);

    return state.pending.size();
}

void x::term::Pty::resize(const x::term::Size size)
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);
    const struct winsize window = winsize_(size);

    if (state.master >= 0) (void)::ioctl(state.master, TIOCSWINSZ, &window);
}

void x::term::Pty::terminate(void)
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);

    if (state.pid <= 0 || state.killer.joinable()) return;
    reap_(state);
    signal_session_(state.pid, SIGHUP);
    signal_session_(state.pid, SIGCONT); // a stopped process gets the hang up once resumed

    // What ignores the hang up is killed after the delay
    state.killer = std::jthread([&state](std::stop_token stop) {
        std::unique_lock<std::mutex> waiting(state.mutex);

        state.ended.wait_for(waiting, stop, KILL_DELAY, [] {return false;});
        if (stop.stop_requested()) return;
        signal_session_(state.pid, SIGKILL);
    });
}

std::optional<int> x::term::Pty::exitCode(void)
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);

    reap_(state);
    return state.exit;
}

long long x::term::Pty::pid(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (state is private to this file)
{
    return this->_state->pid;
}

std::optional<x::term::LineMode> x::term::Pty::lineMode(void) const
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);
    struct termios settings{};

    if (state.master < 0 || ::tcgetattr(state.master, &settings) != 0) return std::nullopt;
    return x::term::LineMode{(settings.c_lflag & ECHO) != 0, (settings.c_lflag & ICANON) != 0};
}

std::optional<x::term::PtyHandover> x::term::Pty::release(void)
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);

    // A terminal asked to end is not handed over: its program is to be killed here
    if (state.master < 0 || state.pid <= 0 || state.killer.joinable()) return std::nullopt;
    reap_(state);
    if (state.exit || ::fcntl(state.master, F_SETFD, 0) != 0) return std::nullopt; // open across the exec
    flush_(state);
    x::term::PtyHandover out{state.master, state.pid, std::move(state.pending), state.line};

    if (state.wake >= 0) ::close(state.wake);
    state.master = -1;
    state.wake = -1;
    state.pid = -1;
    state.pending.clear();
    state.line = 0;
    return out;
}

bool x::term::Pty::adopt(const x::term::PtyHandover& handover)
{
    x::term::Pty::State& state = *this->_state;
    const std::lock_guard lock(state.mutex);
    const pid_t pid = static_cast<pid_t>(handover.pid);
    std::array<char, 128> name{};
    int status = 0;

    if (state.pid > 0 || handover.master < 0 || pid <= 1) return false;
    if (::ptsname_r(handover.master, name.data(), name.size()) != 0) return false; // not the side of a terminal held here
    const pid_t ended = ::waitpid(pid, &status, WNOHANG);
    if (ended != 0 && ended != pid) return false; // not a child of this process

    state.master = handover.master;
    state.pid = pid;
    state.pending = handover.pending;
    state.line = handover.line;
    state.lost = 0;
    state.exit.reset();
    if (ended == pid) state.exit = WIFSIGNALED(status) ? 128 + WTERMSIG(status) : WEXITSTATUS(status);
    state.wake = ::eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    (void)::fcntl(state.master, F_SETFD, FD_CLOEXEC);
    (void)::fcntl(state.master, F_SETFL, ::fcntl(state.master, F_GETFL) | O_NONBLOCK);
    return true;
}

std::intptr_t x::term::Pty::handle(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (state is private to this file)
{
    return this->_state->master;
}
