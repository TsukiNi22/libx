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
##  @file keys.cpp

File Description:
##  A key of Qt as a key of a terminal
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/terminal/TerminalWidget.hpp"

static x::term::KeyCode special(const int key)
{
    switch (key) {
        case Qt::Key_Return:
        case Qt::Key_Enter:     return x::term::KeyCode::Enter;
        case Qt::Key_Escape:    return x::term::KeyCode::Escape;
        case Qt::Key_Tab:
        case Qt::Key_Backtab:   return x::term::KeyCode::Tab;
        case Qt::Key_Backspace: return x::term::KeyCode::Backspace;
        case Qt::Key_Insert:    return x::term::KeyCode::Insert;
        case Qt::Key_Delete:    return x::term::KeyCode::Delete;
        case Qt::Key_Up:        return x::term::KeyCode::Up;
        case Qt::Key_Down:      return x::term::KeyCode::Down;
        case Qt::Key_Left:      return x::term::KeyCode::Left;
        case Qt::Key_Right:     return x::term::KeyCode::Right;
        case Qt::Key_Home:      return x::term::KeyCode::Home;
        case Qt::Key_End:       return x::term::KeyCode::End;
        case Qt::Key_PageUp:    return x::term::KeyCode::PageUp;
        case Qt::Key_PageDown:  return x::term::KeyCode::PageDown;
        default:                return x::term::KeyCode::None;
    }
}

std::optional<x::term::Key> x::ui::to_term_key(const QKeyEvent& event)
{
    const Qt::KeyboardModifiers modifiers = event.modifiers();
    const std::u32string text = event.text().toStdU32String();
    x::term::Key key;

    key.ctrl = modifiers & Qt::ControlModifier;
    key.alt = modifiers & Qt::AltModifier;
    key.shift = modifiers & Qt::ShiftModifier;
    key.code = special(event.key());
    if (event.key() == Qt::Key_Backtab) key.shift = true;
    if (key.code != x::term::KeyCode::None) return key;
    if (event.key() >= Qt::Key_F1 && event.key() <= Qt::Key_F12) {
        key.code = x::term::KeyCode::Function;
        key.function = static_cast<std::uint8_t>(event.key() - Qt::Key_F1 + 1);
        return key;
    }

    key.code = x::term::KeyCode::Char;
    key.shift = false; // already in the character
    // AltGr is Ctrl+Alt on Windows: the character it gives is typed as such
    if (key.ctrl && key.alt && !text.empty() && text.front() >= U' ') {
        key.ctrl = false;
        key.alt = false;
    }
    if (key.ctrl) {
        // The text of Ctrl+A is a control character: the key itself is taken
        if (event.key() < Qt::Key_Space || event.key() > Qt::Key_AsciiTilde) return std::nullopt;
        key.ch = static_cast<char32_t>(event.key());
        if (key.ch >= U'A' && key.ch <= U'Z') key.ch += U'a' - U'A';
        return key;
    }
    if (text.empty()) return std::nullopt;
    key.ch = text.front();
    return key;
}
