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
##  @file keymap.hpp

File Description:
##  Keys by their KeyboardEvent.code name, and their native codes on each system
\**************************************************************/

#ifndef X_DESKTOP_KEYMAP_H
    #define X_DESKTOP_KEYMAP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _nodiscard
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <cstdint>          // std::uint16_t

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct KeyInfo {
    int evdev = 0; // Linux input-event-codes KEY_* (X11 keycode = evdev + 8)
    std::uint16_t scancode = 0; // Windows set 1 scancode, 0 = use the virtual key
    bool extended = false; // Windows KEYEVENTF_EXTENDEDKEY (E0 prefix)
    std::uint16_t virtualKey = 0; // Windows VK_* when there is no usable scancode (Pause)
    int mac = -1; // macOS kVK_*, -1 = no such key
};

struct TextKey {
    std::string_view code; // KeyboardEvent.code of the key
    bool shift = false; // shift needed (US layout)
};

struct LockKeys {
    bool caps = false; // Caps Lock on
    bool num = true; // Num Lock on (the numpad types its digits)
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Codes are positions on the keyboard ("KeyA", "Digit1", "ShiftLeft", "ArrowUp", "F5"...), "" = unknown
_hot _nodiscard std::optional<x::desktop::KeyInfo> key_info(std::string_view code);
_hot _nodiscard std::optional<x::desktop::TextKey> text_key(const char32_t character); // US layout, ASCII only
_hot _nodiscard std::string_view code_from_evdev(const int evdev);
_hot _nodiscard std::string_view code_from_scancode(const std::uint16_t scancode, const bool extended);
_hot _nodiscard std::string_view code_from_mac(const int keycode);

} // namespace end

#endif /* X_DESKTOP_KEYMAP_H */
