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
##  Raw console and secrets of Windows
\**************************************************************/

#define WIN32_LEAN_AND_MEAN
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/term/console.hpp"
#include <windows.h>
#include <array>

//----------------------------------------------------------------//
/* DEFINE */

#define SECRET_LIMIT 4096 // characters of a line typed

//----------------------------------------------------------------//
/* STRUCT */

struct x::term::RawConsole::State {
    HANDLE input = ::GetStdHandle(STD_INPUT_HANDLE);
    HANDLE output = ::GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD formerInput = 0;
    DWORD formerOutput = 0;
    UINT inputPage = 0;
    UINT outputPage = 0;
};

//----------------------------------------------------------------//
/* TOOLS */

// Of the line being typed, put back when Ctrl+C ends the process
static HANDLE hidden_input = INVALID_HANDLE_VALUE;
static DWORD shown_mode = 0;

static BOOL WINAPI show_again(const DWORD event)
{
    (void)event;
    if (hidden_input != INVALID_HANDLE_VALUE) (void)::SetConsoleMode(hidden_input, shown_mode);
    return FALSE; // the next handler ends the process
}

_cold static std::string to_utf8(const wchar_t* text, const std::size_t count)
{
    const int length = ::WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(count), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<std::size_t>(length > 0 ? length : 0), '\0');

    if (length > 0) (void)::WideCharToMultiByte(CP_UTF8, 0, text, static_cast<int>(count), out.data(), length, nullptr, nullptr);
    return out;
}

// From a pipe or a file, byte by byte: nothing after the line is consumed
_cold static std::optional<std::string> read_line(const HANDLE input)
{
    std::string line;
    char c = '\0';
    DWORD count = 0;
    bool read = false;

    while (::ReadFile(input, &c, 1, &count, nullptr) && count == 1) {
        read = true;
        if (c == '\n') break;
        line += c;
    }
    if (!read) return std::nullopt;
    if (line.ends_with('\r')) line.pop_back();
    return line;
}

//----------------------------------------------------------------//
/* FUNCTION */

x::term::RawConsole::RawConsole()
: _state{std::make_unique<State>()}
{
    State& state = *this->_state;

    if (!::GetConsoleMode(state.input, &state.formerInput) || !::GetConsoleMode(state.output, &state.formerOutput))
        throw utils::exception::ErrorException(utils::exception::InternalCode::CliTTY, "standard input and output must be a console");
    state.inputPage = ::GetConsoleCP();
    state.outputPage = ::GetConsoleOutputCP();
    (void)::SetConsoleCP(CP_UTF8);
    (void)::SetConsoleOutputCP(CP_UTF8);
    (void)::SetConsoleMode(state.input, ENABLE_VIRTUAL_TERMINAL_INPUT);
    (void)::SetConsoleMode(state.output, state.formerOutput | ENABLE_VIRTUAL_TERMINAL_PROCESSING | DISABLE_NEWLINE_AUTO_RETURN);
}

x::term::RawConsole::~RawConsole()
{
    (void)::SetConsoleMode(this->_state->input, this->_state->formerInput);
    (void)::SetConsoleMode(this->_state->output, this->_state->formerOutput);
    (void)::SetConsoleCP(this->_state->inputPage);
    (void)::SetConsoleOutputCP(this->_state->outputPage);
}

x::term::Size x::term::RawConsole::size(void) const
{
    CONSOLE_SCREEN_BUFFER_INFO info = {};

    if (!::GetConsoleScreenBufferInfo(this->_state->output, &info)) return {80, 24};
    return {info.srWindow.Right - info.srWindow.Left + 1, info.srWindow.Bottom - info.srWindow.Top + 1};
}

bool x::term::RawConsole::read(std::string& out, const std::chrono::milliseconds timeout)
{
    INPUT_RECORD record = {};
    DWORD count = 0;
    std::array<char, 4096> buffer;
    DWORD read = 0;

    if (::WaitForSingleObject(this->_state->input, static_cast<DWORD>(timeout.count())) != WAIT_OBJECT_0) return true;
    // ReadFile would block on a resize, a focus or a lone modifier: those are taken out first
    while (::PeekConsoleInputW(this->_state->input, &record, 1, &count) && count == 1) {
        if (record.EventType == KEY_EVENT && record.Event.KeyEvent.bKeyDown && record.Event.KeyEvent.uChar.UnicodeChar != 0) break;
        (void)::ReadConsoleInputW(this->_state->input, &record, 1, &count);
    }
    if (count == 0) return true;
    if (!::ReadFile(this->_state->input, buffer.data(), static_cast<DWORD>(buffer.size()), &read, nullptr)) return false;
    out.append(buffer.data(), read);
    return true;
}

void x::term::RawConsole::write(std::string_view bytes)
{
    while (!bytes.empty()) {
        DWORD written = 0;

        if (!::WriteFile(this->_state->output, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr) || written == 0) return;
        bytes.remove_prefix(written);
    }
}

std::optional<std::string> x::term::read_secret(std::string_view prompt)
{
    const HANDLE input = ::GetStdHandle(STD_INPUT_HANDLE);
    const HANDLE errors = ::GetStdHandle(STD_ERROR_HANDLE);
    DWORD former = 0;
    std::array<wchar_t, SECRET_LIMIT> line;
    DWORD count = 0;
    DWORD written = 0;

    if (!::GetConsoleMode(input, &former)) return read_line(input);
    (void)::WriteFile(errors, prompt.data(), static_cast<DWORD>(prompt.size()), &written, nullptr);
    hidden_input = input;
    shown_mode = former;
    (void)::SetConsoleCtrlHandler(&show_again, TRUE);
    (void)::SetConsoleMode(input, (former | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT) & ~static_cast<DWORD>(ENABLE_ECHO_INPUT));
    const BOOL read = ::ReadConsoleW(input, line.data(), static_cast<DWORD>(line.size()), &count, nullptr);
    (void)::SetConsoleMode(input, former);
    (void)::SetConsoleCtrlHandler(&show_again, FALSE);
    hidden_input = INVALID_HANDLE_VALUE;
    (void)::WriteFile(errors, "\r\n", 2, &written, nullptr);
    if (!read || count == 0) return std::nullopt;

    while (count > 0 && (line[count - 1] == L'\n' || line[count - 1] == L'\r')) --count;
    std::string secret = to_utf8(line.data(), count);
    (void)::SecureZeroMemory(line.data(), line.size() * sizeof(wchar_t));
    return secret;
}
