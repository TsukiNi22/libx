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
##  Console of the program: raw mode, size, input (Windows)
\**************************************************************/

#define _Attribute
#define _Exception
#ifndef NOMINMAX
    #define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#include <utils/utils.hpp>
#include "x/term/tui/terminal/ITerminal.hpp"
#include "x/term/tui/terminal/sequences.hpp"
#include "x/term/platform/signals.hpp"
#include "x/term/text/unicode.hpp"
#include <windows.h>
#include <algorithm>
#include <csignal>
#include <array>

static volatile std::sig_atomic_t signalled = 0;
static constexpr std::array<int, 3> SIGNALS = {SIGINT, SIGTERM, SIGBREAK}; // no SIGHUP on Windows
static std::array<void (*)(int), 3> former = {};

static void note_signal(const int number)
{
    // The CRT resets the handler on delivery: a second one ends the program
    signalled = number;
    (void)std::signal(number, note_signal); // Windows gives the signal back to its default handler
}

x::term::platform::SignalCatch::SignalCatch(const bool active)
: _active{active}
{
    if (!this->_active) return;
    signalled = 0;
    for (std::size_t i = 0; i < SIGNALS.size(); ++i) {
        former[i] = std::signal(SIGNALS[i], note_signal);
        if (former[i] == SIG_IGN) (void)std::signal(SIGNALS[i], SIG_IGN);
    }
}

x::term::platform::SignalCatch::~SignalCatch()
{
    if (!this->_active) return;
    for (std::size_t i = 0; i < SIGNALS.size(); ++i)
        if (former[i] != SIG_ERR) (void)std::signal(SIGNALS[i], former[i]);
}

int x::term::platform::SignalCatch::caught(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (signalled is private to this file)
{
    return this->_active ? static_cast<int>(signalled) : 0;
}

class WindowsTerminal final: public x::term::ITerminal {
    private:
        HANDLE _input = ::GetStdHandle(STD_INPUT_HANDLE);
        HANDLE _output = ::GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD _inputMode = 0;
        DWORD _outputMode = 0;
        UINT _inputPage = 0;
        UINT _outputPage = 0;
        x::term::TerminalModes _modes;
        std::string _carry; // bytes read that did not fit
        char32_t _high = 0; // first half of a character out of the basic plane
        bool _entered = false;

        // ---------- Pre-Function -------- //
        void key_(const KEY_EVENT_RECORD& key);

    public:
        // ---------- Pre-Function -------- //
        void enter(const x::term::TerminalModes& modes) override;
        void leave(void) noexcept override;
        _nodiscard x::term::Size size(void) const override;
        _nodiscard std::size_t read(std::span<char> out, const std::chrono::milliseconds timeout) override;
        void write(std::string_view bytes) override;

        // ----------- Destructor --------- //
        ~WindowsTerminal() override;
};

WindowsTerminal::~WindowsTerminal()
{
    this->leave();
}

void WindowsTerminal::enter(const x::term::TerminalModes& modes)
{
    if (this->_entered) return;
    if (!::GetConsoleMode(this->_input, &this->_inputMode) || !::GetConsoleMode(this->_output, &this->_outputMode))
        throw utils::exception::ErrorException(utils::exception::InternalCode::CliTTY, "not a console");
    DWORD input = this->_inputMode | ENABLE_VIRTUAL_TERMINAL_INPUT | ENABLE_WINDOW_INPUT | ENABLE_EXTENDED_FLAGS;

    // Quick edit would keep the mouse for the console
    input &= ~static_cast<DWORD>(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT | ENABLE_QUICK_EDIT_MODE);
    if (modes.mouse) input |= ENABLE_MOUSE_INPUT;
    if (!::SetConsoleMode(this->_input, input) || !::SetConsoleMode(this->_output, this->_outputMode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
        ::SetConsoleMode(this->_input, this->_inputMode);
        throw utils::exception::ErrorException(utils::exception::InternalCode::CliTTY, "console without virtual terminal sequences");
    }
    this->_inputPage = ::GetConsoleCP();
    this->_outputPage = ::GetConsoleOutputCP();
    ::SetConsoleCP(CP_UTF8);
    ::SetConsoleOutputCP(CP_UTF8);
    this->_modes = modes;
    this->_entered = true;
    this->write(x::term::platform::enter_sequence(modes));
}

void WindowsTerminal::leave(void) noexcept
{
    if (!this->_entered) return;
    this->_entered = false;
    // A console that is gone has nothing to restore
    try {
        this->write(x::term::platform::leave_sequence(this->_modes));
    } catch (...) {
        /* Nothing */
    }
    ::SetConsoleMode(this->_input, this->_inputMode);
    ::SetConsoleMode(this->_output, this->_outputMode);
    ::SetConsoleCP(this->_inputPage);
    ::SetConsoleOutputCP(this->_outputPage);
}

x::term::Size WindowsTerminal::size(void) const
{
    CONSOLE_SCREEN_BUFFER_INFO info = {};

    if (!::GetConsoleScreenBufferInfo(this->_output, &info)) return {};
    return {info.srWindow.Right - info.srWindow.Left + 1, info.srWindow.Bottom - info.srWindow.Top + 1};
}

void WindowsTerminal::key_(const KEY_EVENT_RECORD& key)
{
    const char32_t unit = static_cast<char32_t>(key.uChar.UnicodeChar);

    // A character composed with Alt comes on the release of Alt
    if (!key.bKeyDown && key.wVirtualKeyCode != VK_MENU) return;
    if (unit == 0) {
        if (key.bKeyDown && key.wVirtualKeyCode == VK_SPACE && (key.dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) != 0) this->_carry += '\0';
        return;
    }
    if (unit >= 0xD800 && unit <= 0xDBFF) {
        this->_high = unit;
        return;
    }
    char32_t ch = unit;
    if (unit >= 0xDC00 && unit <= 0xDFFF && this->_high != 0) ch = 0x10000 + ((this->_high - 0xD800) << 10) + (unit - 0xDC00);
    this->_high = 0;
    for (WORD i = 0; i < std::max<WORD>(key.wRepeatCount, 1); ++i)
        x::term::encode_utf8(ch, this->_carry);
}

std::size_t WindowsTerminal::read(std::span<char> out, const std::chrono::milliseconds timeout)
{
    if (this->_carry.empty()) {
        const DWORD ready = ::WaitForSingleObject(this->_input, static_cast<DWORD>(timeout.count()));

        if (ready == WAIT_TIMEOUT) return 0;
        if (ready != WAIT_OBJECT_0) return x::term::ITerminal::CLOSED;
        std::array<INPUT_RECORD, 128> records = {};
        DWORD count = 0;
        if (!::ReadConsoleInputW(this->_input, records.data(), static_cast<DWORD>(records.size()), &count)) return x::term::ITerminal::CLOSED;
        for (DWORD i = 0; i < count; ++i) {
            if (records[i].EventType == KEY_EVENT) this->key_(records[i].Event.KeyEvent);
        }
    }
    const std::size_t size = std::min(out.size(), this->_carry.size());
    std::copy_n(this->_carry.begin(), size, out.begin());
    this->_carry.erase(0, size);
    return size;
}

void WindowsTerminal::write(std::string_view bytes)
{
    while (!bytes.empty()) {
        DWORD written = 0;

        if (!::WriteFile(this->_output, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr) || written == 0)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "console: error " + std::to_string(::GetLastError()));
        bytes.remove_prefix(written);
    }
}

bool x::term::is_terminal(void)
{
    DWORD mode = 0;

    return ::GetConsoleMode(::GetStdHandle(STD_INPUT_HANDLE), &mode) && ::GetConsoleMode(::GetStdHandle(STD_OUTPUT_HANDLE), &mode);
}

std::unique_ptr<x::term::ITerminal> x::term::make_terminal(void)
{
    if (!x::term::is_terminal()) throw utils::exception::ErrorException(utils::exception::InternalCode::CliTTY, "standard input and output must be a console");
    return std::make_unique<WindowsTerminal>();
}
