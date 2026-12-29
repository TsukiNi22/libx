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
##  @file Key.hpp

File Description:
##  Keys, mouse and events of a terminal interface
\**************************************************************/

#ifndef X_TERM_KEY_H
    #define X_TERM_KEY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "../../grid/Cell.hpp"  // x::term::Point, Size
    #include <string_view>          // std::string_view
    #include <optional>             // std::optional
    #include <variant>              // std::variant
    #include <cstdint>              // std::uint8_t
    #include <string>               // std::string

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class KeyCode: std::uint8_t {
    None,
    Char, // Key::ch, maybe with ctrl or alt
    Enter,
    Escape,
    Tab, // with shift: back tab
    Backspace,
    Insert,
    Delete,
    Up,
    Down,
    Left,
    Right,
    Home,
    End,
    PageUp,
    PageDown,
    Function, // Key::function: F1-F12
};

enum class MouseButton: std::uint8_t {
    None, // a move without button
    Left,
    Middle,
    Right,
    WheelUp,
    WheelDown,
    WheelLeft,
    WheelRight,
};

enum class MouseAction: std::uint8_t {
    Press,
    Release,
    Move, // with a button: a drag
};

//----------------------------------------------------------------//
/* STRUCT */
struct Key {
    x::term::KeyCode code = x::term::KeyCode::None;
    char32_t ch = 0;
    std::uint8_t function = 0;
    bool ctrl = false;
    bool alt = false;
    bool shift = false;

    bool operator==(const Key& other) const = default;
};

struct Mouse {
    x::term::MouseButton button = x::term::MouseButton::None;
    x::term::MouseAction action = x::term::MouseAction::Press;
    x::term::Point at;
    bool ctrl = false;
    bool alt = false;
    bool shift = false;

    bool operator==(const Mouse& other) const = default;
};

struct Paste {
    std::string text;
    bool cut = false; // too long: only the start is here

    bool operator==(const Paste& other) const = default;
};

struct Resize {
    x::term::Size size;

    bool operator==(const Resize& other) const = default;
};

//----------------------------------------------------------------//
/* TYPEDEF */
using Event = std::variant<x::term::Key, x::term::Mouse, x::term::Paste, x::term::Resize>;

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string key_name(const x::term::Key& key); // "a", "ctrl+s", "shift+tab", "alt+up", "f1", "space"
_nodiscard std::optional<x::term::Key> parse_key(std::string_view name); // the reverse of key_name
_nodiscard bool is_key(const x::term::Event& event, std::string_view name); // a key event of this name

} // namespace end

#endif /* X_TERM_KEY_H */
