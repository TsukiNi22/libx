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
##  @file Terminal.cpp

File Description:
##  Terminal of the program: raw mode, size, input (Linux)
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/term/tui/terminal/ITerminal.hpp"
#include "x/term/tui/terminal/sequences.hpp"
#include "x/term/platform/signals.hpp"
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <cstring>
#include <csignal>
#include <cerrno>
#include <poll.h>
#include <array>

static volatile std::sig_atomic_t signalled = 0;
static constexpr std::array<int, 3> SIGNALS = {SIGINT, SIGTERM, SIGHUP};
static std::array<struct sigaction, 3> former = {};

// Only async signal safe calls
static void note_signal(const int number)
{
    if (signalled != 0) {
        (void)std::signal(number, SIG_DFL);
        (void)std::raise(number);
    }
    signalled = number;
}

x::term::platform::SignalCatch::SignalCatch(const bool active)
: _active{active}
{
    if (!this->_active) return;
    signalled = 0;
    struct sigaction action = {};
    action.sa_handler = note_signal;
    (void)::sigemptyset(&action.sa_mask);
    action.sa_flags = SA_NODEFER; // the second one must be delivered while the first is handled

    for (std::size_t i = 0; i < SIGNALS.size(); ++i) {
        if (::sigaction(SIGNALS[i], nullptr, &former[i]) != 0 || former[i].sa_handler == SIG_IGN) continue;
        (void)::sigaction(SIGNALS[i], &action, nullptr);
    }
}

x::term::platform::SignalCatch::~SignalCatch()
{
    if (!this->_active) return;
    for (std::size_t i = 0; i < SIGNALS.size(); ++i)
        (void)::sigaction(SIGNALS[i], &former[i], nullptr);
}

int x::term::platform::SignalCatch::caught(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (signalled is private to this file)
{
    return this->_active ? static_cast<int>(signalled) : 0;
}

class LinuxTerminal final: public x::term::ITerminal {
    private:
        struct termios _saved = {};
        x::term::TerminalModes _modes;
        bool _entered = false;

    public:
        // ---------- Pre-Function -------- //
        void enter(const x::term::TerminalModes& modes) override;
        void leave(void) noexcept override;
        _nodiscard x::term::Size size(void) const override;
        _nodiscard std::size_t read(std::span<char> out, const std::chrono::milliseconds timeout) override;
        void write(std::string_view bytes) override;

        // ----------- Destructor --------- //
        ~LinuxTerminal() override;
};

LinuxTerminal::~LinuxTerminal()
{
    this->leave();
}

void LinuxTerminal::enter(const x::term::TerminalModes& modes)
{
    if (this->_entered) return;
    if (::tcgetattr(STDIN_FILENO, &this->_saved) != 0) throw utils::exception::ErrorException(utils::exception::InternalCode::CliTTY, std::strerror(errno));
    struct termios raw = this->_saved;

    raw.c_iflag &= ~static_cast<tcflag_t>(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~static_cast<tcflag_t>(OPOST);
    raw.c_cflag |= CS8;
    raw.c_lflag &= ~static_cast<tcflag_t>(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    if (::tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) throw utils::exception::ErrorException(utils::exception::InternalCode::CliTTY, std::strerror(errno));
    this->_modes = modes;
    this->_entered = true;
    this->write(x::term::platform::enter_sequence(modes));
}

void LinuxTerminal::leave(void) noexcept
{
    if (!this->_entered) return;
    this->_entered = false;
    // A terminal that is gone has nothing to restore
    try {
        this->write(x::term::platform::leave_sequence(this->_modes));
    } catch (...) {
        /* Nothing */
    }
    (void)::tcsetattr(STDIN_FILENO, TCSAFLUSH, &this->_saved);
}

x::term::Size LinuxTerminal::size(void) const
{
    struct winsize window = {};

    if (::ioctl(STDOUT_FILENO, TIOCGWINSZ, &window) != 0 || window.ws_col == 0 || window.ws_row == 0) return {};
    return {window.ws_col, window.ws_row};
}

std::size_t LinuxTerminal::read(std::span<char> out, const std::chrono::milliseconds timeout)
{
    struct pollfd file = {STDIN_FILENO, POLLIN, 0};
    const int ready = ::poll(&file, 1, static_cast<int>(timeout.count()));

    // Interrupted, as by a resize: the caller looks at the size again
    if (ready == 0 || (ready < 0 && errno == EINTR)) return 0;
    if (ready < 0) return x::term::ITerminal::CLOSED;
    const ssize_t size = ::read(STDIN_FILENO, out.data(), out.size());
    if (size > 0) return static_cast<std::size_t>(size);
    return size < 0 && (errno == EINTR || errno == EAGAIN) ? 0 : x::term::ITerminal::CLOSED;
}

void LinuxTerminal::write(std::string_view bytes)
{
    while (!bytes.empty()) {
        const ssize_t written = ::write(STDOUT_FILENO, bytes.data(), bytes.size());

        if (written >= 0) {
            bytes.remove_prefix(static_cast<std::size_t>(written));
            continue;
        }
        if (errno == EAGAIN) {
            struct pollfd file = {STDOUT_FILENO, POLLOUT, 0};
            (void)::poll(&file, 1, -1);
        } else if (errno != EINTR)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Write, std::strerror(errno));
    }
}

bool x::term::is_terminal(void) // xstyle: ignore CPP-SINGLE-STATEMENT (needs the system headers)
{
    return ::isatty(STDIN_FILENO) == 1 && ::isatty(STDOUT_FILENO) == 1;
}

std::unique_ptr<x::term::ITerminal> x::term::make_terminal(void)
{
    if (!x::term::is_terminal()) throw utils::exception::ErrorException(utils::exception::InternalCode::CliTTY, "standard input and output must be a terminal");
    return std::make_unique<LinuxTerminal>();
}
