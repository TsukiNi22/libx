/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file wayland.hpp

File Description:
##  The bytes of the Wayland protocol and the keymaps of a virtual keyboard
\**************************************************************/

// xstyle: ignore-next 2 CPP-GUARD-NAME (another header has this file name, the guards must differ)
#ifndef X_DESKTOP_WAYLANDWIRE_H
    #define X_DESKTOP_WAYLANDWIRE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _hot, _nodiscard
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <cstdint>          // std::uint8_t, std::uint16_t, std::uint32_t
    #include <cstddef>          // std::size_t
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// A message of the compositor
struct WaylandEvent {
    std::uint32_t object = 0;
    std::uint16_t opcode = 0;
    std::vector<std::uint32_t> words; // its arguments
};

//----------------------------------------------------------------//
/* CLASS */

// A request: the object, then each argument as the protocol orders them
class WaylandMessage {
    private:
        std::vector<std::uint32_t> _words; // object, size and opcode, arguments

    public:
        // ---------- Pre-Function -------- //
        x::desktop::WaylandMessage& add(const std::uint32_t value); // uint, int, fixed, object, new id
        x::desktop::WaylandMessage& add(std::string_view text); // string
        _nodiscard std::vector<std::uint32_t> words(void) const; // with the size filled

        // ---------- Constructor --------- //
        WaylandMessage(const std::uint32_t object, const std::uint16_t opcode): _words{object, opcode} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* wire */
// The first message of what was received, taken out of it. nullopt: not whole yet
_hot _nodiscard std::optional<x::desktop::WaylandEvent> take_event(std::vector<std::uint8_t>& received);
_nodiscard std::string wayland_string(const std::vector<std::uint32_t>& words, std::size_t& at); // at: moved past it

/* keymaps, as xkbcommon reads them */
_cold _nodiscard std::string base_keymap(void); // the evdev codes of a US keyboard
/* one key per character: the key of characters[i] has the evdev code i + 1. 240 at most */
_nodiscard std::string character_keymap(const std::u32string& characters);

} // namespace end

#endif /* X_DESKTOP_WAYLANDWIRE_H */
