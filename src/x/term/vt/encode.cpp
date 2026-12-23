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
##  @file encode.cpp

File Description:
##  Keys and mouse sent back to the program of a terminal
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/text/unicode.hpp"
#include "x/term/vt/encode.hpp"
#include <array>

// Parameter of the modifiers of xterm: 1 + shift + 2 alt + 4 ctrl
static int modifiers_(const x::term::Key& key)
{
    return 1 + (key.shift ? 1 : 0) + (key.alt ? 2 : 0) + (key.ctrl ? 4 : 0);
}

// "ESC [ A", "ESC [ 1 ; m A" with modifiers
static std::string letter_(const x::term::Key& key, const char final, const bool application)
{
    const int modifiers = modifiers_(key);

    if (modifiers > 1) return "\x1b[1;" + std::to_string(modifiers) + final;
    return std::string(application ? "\x1bO" : "\x1b[") + final;
}

// "ESC [ n ~", "ESC [ n ; m ~" with modifiers
static std::string tilde_(const x::term::Key& key, const int number)
{
    const int modifiers = modifiers_(key);

    return "\x1b[" + std::to_string(number) + (modifiers > 1 ? ";" + std::to_string(modifiers) : "") + "~";
}

static std::string character_(const x::term::Key& key)
{
    std::string out = key.alt ? "\x1b" : "";

    if (!key.ctrl) {
        x::term::encode_utf8(key.ch, out);
        return out;
    }
    if (key.ch >= U'a' && key.ch <= U'z') out += static_cast<char>(key.ch - U'a' + 1);
    else if (key.ch >= U'@' && key.ch <= U'_') out += static_cast<char>(key.ch - U'@');
    else if (key.ch == U' ') out += '\0';
    else if (key.ch == U'?') out += '\x7f';
    else x::term::encode_utf8(key.ch, out);
    return out;
}

std::string x::term::encode_key(const x::term::Key& key, const x::term::Modes& modes)
{
    static constexpr std::array<int, 8> FUNCTION = {15, 17, 18, 19, 20, 21, 23, 24}; // F5-F12
    const std::string alt = key.alt ? "\x1b" : "";

    switch (key.code) {
        case x::term::KeyCode::Char:      return character_(key);
        case x::term::KeyCode::Enter:     return alt + "\r";
        case x::term::KeyCode::Escape:    return alt + "\x1b";
        case x::term::KeyCode::Tab:       return key.shift ? "\x1b[Z" : alt + "\t";
        case x::term::KeyCode::Backspace: return alt + (key.ctrl ? "\x08" : "\x7f");
        case x::term::KeyCode::Up:        return letter_(key, 'A', modes.application_cursor);
        case x::term::KeyCode::Down:      return letter_(key, 'B', modes.application_cursor);
        case x::term::KeyCode::Right:     return letter_(key, 'C', modes.application_cursor);
        case x::term::KeyCode::Left:      return letter_(key, 'D', modes.application_cursor);
        case x::term::KeyCode::Home:      return letter_(key, 'H', modes.application_cursor);
        case x::term::KeyCode::End:       return letter_(key, 'F', modes.application_cursor);
        case x::term::KeyCode::Insert:    return tilde_(key, 2);
        case x::term::KeyCode::Delete:    return tilde_(key, 3);
        case x::term::KeyCode::PageUp:    return tilde_(key, 5);
        case x::term::KeyCode::PageDown:  return tilde_(key, 6);
        case x::term::KeyCode::Function:
            if (key.function >= 1 && key.function <= 4) return letter_(key, static_cast<char>('P' + key.function - 1), true);
            if (key.function >= 5 && key.function <= 12) return tilde_(key, FUNCTION[key.function - 5]);
            break;
        case x::term::KeyCode::None: break;
    }
    return {};
}

std::string x::term::encode_mouse(const x::term::Mouse& mouse, const x::term::Modes& modes)
{
    static constexpr std::array<int, 8> BUTTONS = {3, 0, 1, 2, 64, 65, 66, 67}; // in the order of MouseButton
    const bool motion = mouse.action == x::term::MouseAction::Move;

    if (!modes.mouse() || mouse.at.x < 0 || mouse.at.y < 0) return {};
    if (motion && !modes.mouse_motion && (!modes.mouse_drag || mouse.button == x::term::MouseButton::None)) return {};
    const int code = BUTTONS[static_cast<std::size_t>(mouse.button)] + (mouse.shift ? 4 : 0) + (mouse.alt ? 8 : 0) + (mouse.ctrl ? 16 : 0) + (motion ? 32 : 0);
    const bool release = mouse.action == x::term::MouseAction::Release;

    if (modes.mouse_sgr) return "\x1b[<" + std::to_string(code) + ";" + std::to_string(mouse.at.x + 1) + ";" + std::to_string(mouse.at.y + 1) + (release ? 'm' : 'M');

    // Old form: one byte each, no column past 223
    if (mouse.at.x > 222 || mouse.at.y > 222) return {};
    std::string out = "\x1b[M";
    out += static_cast<char>(32 + (release ? 3 : code));
    out += static_cast<char>(33 + mouse.at.x);
    out += static_cast<char>(33 + mouse.at.y);
    return out;
}

std::string x::term::encode_paste(std::string_view text, const x::term::Modes& modes)
{
    std::string out = modes.bracketed_paste ? "\x1b[200~" : "";
    char previous = '\0';

    // No control character goes through: a pasted text can not end the bracket or run a command of the terminal
    for (const char c: text) {
        const unsigned char byte = static_cast<unsigned char>(c);

        if (c == '\n') {
            if (previous != '\r') out += '\r';
        } else if (c == '\r' || c == '\t' || (byte >= 0x20 && byte != 0x7F))
            out += c;
        previous = c;
    }
    if (modes.bracketed_paste) out += "\x1b[201~";
    return out;
}
