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
##  @file Console.cpp

File Description:
##  Raw terminal and secrets of Linux
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/term/platform/signals.hpp"
#include "x/term/console.hpp"
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <csignal>
#include <cstring>
#include <cerrno>
#include <poll.h>
#include <array>

//----------------------------------------------------------------//
/* DEFINE */

#define SECRET_RESERVE 256 // no copy left behind by a growing string, up to there

//----------------------------------------------------------------//
/* STRUCT */

struct x::term::RawConsole::State {
    struct termios former = {};
};

//----------------------------------------------------------------//
/* TOOLS */

_hot static void write_all(const int file, std::string_view bytes)
{
    while (!bytes.empty()) {
        const ssize_t written = ::write(file, bytes.data(), bytes.size());

        if (written > 0) {
            bytes.remove_prefix(static_cast<std::size_t>(written));
        } else if (written < 0 && errno == EAGAIN) {
            struct pollfd ready = {file, POLLOUT, 0};
            (void)::poll(&ready, 1, -1);
        } else if (written == 0 || errno != EINTR) {
            return;
        }
    }
}

//----------------------------------------------------------------//
/* FUNCTION */

x::term::RawConsole::RawConsole()
: _state{std::make_unique<State>()}
{
    if (::isatty(STDIN_FILENO) == 0 || ::tcgetattr(STDIN_FILENO, &this->_state->former) != 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::CliTTY, "standard input must be a terminal");

    struct termios raw = this->_state->former;

    ::cfmakeraw(&raw);
    if (::tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) throw utils::exception::ErrorException(utils::exception::InternalCode::CliTTY, std::strerror(errno));
}

x::term::RawConsole::~RawConsole()
{
    (void)::tcsetattr(STDIN_FILENO, TCSADRAIN, &this->_state->former);
}

x::term::Size x::term::RawConsole::size(void) const
{
    struct winsize window = {};

    if (::ioctl(STDOUT_FILENO, TIOCGWINSZ, &window) != 0 || window.ws_col == 0 || window.ws_row == 0) return {80, 24};
    return {window.ws_col, window.ws_row};
}

bool x::term::RawConsole::read(std::string& out, const std::chrono::milliseconds timeout)
{
    struct pollfd entry = {STDIN_FILENO, POLLIN, 0};
    std::array<char, 4096> buffer;

    if (::poll(&entry, 1, static_cast<int>(timeout.count())) <= 0) return true; // nothing yet, or a resize

    const ssize_t count = ::read(STDIN_FILENO, buffer.data(), buffer.size());
    if (count > 0) {
        out.append(buffer.data(), static_cast<std::size_t>(count));
        return true;
    }
    return count < 0 && (errno == EINTR || errno == EAGAIN);
}

void x::term::RawConsole::write(std::string_view bytes) // xstyle: ignore CPP-SINGLE-STATEMENT (write_all is local to this platform file)
{
    write_all(STDOUT_FILENO, bytes);
}

std::optional<std::string> x::term::read_secret(std::string_view prompt)
{
    struct termios former = {};
    const bool terminal = ::isatty(STDIN_FILENO) == 1 && ::tcgetattr(STDIN_FILENO, &former) == 0;
    std::string secret;
    bool read = false;
    int interrupted = 0;

    secret.reserve(SECRET_RESERVE);
    {
        // A Ctrl+C here must not leave the terminal without echo: noted, put back, then delivered
        const x::term::platform::SignalCatch signals(terminal);
        if (terminal) {
            struct termios hidden = former;
            hidden.c_lflag &= ~static_cast<tcflag_t>(ECHO);
            write_all(STDERR_FILENO, prompt);
            (void)::tcsetattr(STDIN_FILENO, TCSAFLUSH, &hidden);
        }

        char c = '\0';
        while (signals.caught() == 0) {
            const ssize_t count = ::read(STDIN_FILENO, &c, 1);
            if (count < 0 && errno == EINTR) continue;
            if (count <= 0) break;
            read = true;
            if (c == '\n') break;
            secret += c;
        }
        interrupted = signals.caught();
        if (terminal) {
            (void)::tcsetattr(STDIN_FILENO, TCSAFLUSH, &former);
            write_all(STDERR_FILENO, "\n");
        }
    }
    if (interrupted != 0) {
        (void)std::raise(interrupted);
        return std::nullopt;
    }
    if (!read) return std::nullopt;
    if (secret.ends_with('\r')) secret.pop_back();
    return secret;
}
