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
##  @file TerminalDriver.cpp

File Description:
##  User of a terminal application: keys in, screen out
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include <x/testkit/term/TerminalDriver.hpp>
#include <x/term/tui/input/Key.hpp>
#include <x/term/vt/encode.hpp>
#include <x/term/pty/Pty.hpp>
#include <algorithm>
#include <thread>
#include <array>

static constexpr std::chrono::milliseconds STEP{50};
static constexpr std::chrono::milliseconds EXIT_STEP{10};

x::testkit::TerminalDriver::TerminalDriver()
: TerminalDriver(std::make_unique<x::term::Pty>())
{
    /* Nothing */
}

x::testkit::TerminalDriver::TerminalDriver(std::unique_ptr<x::term::IPty> pty)
: _pty{std::move(pty)}, _screen{x::term::Size{}}
{
    if (!this->_pty) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "a driver needs a terminal");
}

void x::testkit::TerminalDriver::start(const x::term::PtyOptions& options)
{
    this->_screen.resize(options.size);
    this->_pty->start(options);
}

void x::testkit::TerminalDriver::type(std::string_view text)
{
    this->_pty->write(text);
}

void x::testkit::TerminalDriver::press(std::string_view key)
{
    const std::optional<x::term::Key> parsed = x::term::parse_key(key);

    if (!parsed) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "unknown key: " + std::string(key));
    this->_pty->write(x::term::encode_key(*parsed, this->_screen.modes()));
}

void x::testkit::TerminalDriver::click(const int x, const int y)
{
    x::term::Mouse mouse;

    mouse.button = x::term::MouseButton::Left;
    mouse.at = {x, y};
    std::string bytes = x::term::encode_mouse(mouse, this->_screen.modes());
    mouse.action = x::term::MouseAction::Release;
    bytes += x::term::encode_mouse(mouse, this->_screen.modes());
    if (!bytes.empty()) this->_pty->write(bytes);
}

void x::testkit::TerminalDriver::resize(const x::term::Size size)
{
    this->_screen.resize(size);
    this->_pty->resize(size);
}

bool x::testkit::TerminalDriver::waitText(std::string_view text, const std::chrono::milliseconds timeout)
{
    return this->wait_([this, text](void) {return this->_screen.text().find(text) != std::string::npos;}, timeout);
}

std::optional<int> x::testkit::TerminalDriver::waitExit(const std::chrono::milliseconds timeout)
{
    (void)this->wait_([this](void) {return this->_closed && this->_pty->exitCode().has_value();}, timeout);
    return this->_pty->exitCode();
}

void x::testkit::TerminalDriver::pump(const std::chrono::milliseconds duration)
{
    (void)this->wait_([](void) {return false;}, duration);
}

bool x::testkit::TerminalDriver::wait_(const std::function<bool(void)>& done, const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;
    std::array<char, 8192> buffer = {};

    while (true) {
        if (done()) return true;
        const std::chrono::milliseconds left = std::chrono::ceil<std::chrono::milliseconds>(end - std::chrono::steady_clock::now());

        if (left.count() <= 0) return false; // too late
        if (this->_closed) {
            if (this->_pty->exitCode()) return done(); // nothing more will come
            std::this_thread::sleep_for(EXIT_STEP);
            continue;
        }
        const std::size_t size = this->_pty->read(buffer, std::min(left, STEP));
        if (size == x::term::IPty::CLOSED) {
            this->_closed = true;
            continue;
        }
        const std::string_view bytes(buffer.data(), size);

        this->_output += bytes;
        this->_screen.feed(bytes);
        // The reports the application asked for
        const std::string replies = this->_screen.takeReplies();
        if (!replies.empty()) this->_pty->write(replies);
    }
}
