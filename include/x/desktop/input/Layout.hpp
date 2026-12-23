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
##  @file Layout.hpp

File Description:
##  Keyboard layout of the session: which key types which character
\**************************************************************/

#ifndef X_DESKTOP_LAYOUT_H
    #define X_DESKTOP_LAYOUT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _cold, _nodiscard
    #include <unordered_map>    // std::unordered_map
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <cstdint>          // std::uint32_t
    #include <string>           // std::string

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct LayoutKey {
    int evdev = 0;
    bool shift = false;
    bool altgr = false;

    bool operator==(const x::desktop::LayoutKey&) const = default;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * A table filled by the backend (xkbcommon on Linux) or by a test
 * For a character typed by several keys, the one needing the fewest modifiers is kept
*/
class Layout {
    private:
        std::unordered_map<char32_t, x::desktop::LayoutKey> _keys; // character -> its key
        std::unordered_map<std::uint32_t, x::desktop::LayoutKey> _dead; // xkb dead keysym -> its key
        std::unordered_map<std::uint32_t, char32_t> _characters; // <evdev, shift, altgr> -> character
        std::string _name = ""; // ex: "fr(oss)", empty = not loaded

    public:
        // ---------- Pre-Function -------- //
        void add(const char32_t character, const x::desktop::LayoutKey& key);
        _hot _nodiscard std::optional<x::desktop::LayoutKey> find(const char32_t character) const;
        _hot _nodiscard std::optional<x::desktop::LayoutKey> dead(const std::uint32_t keysym) const;
        _hot _nodiscard std::optional<char32_t> character(const int evdev, const bool shift, const bool altgr) const;
        _hot _nodiscard std::string textOf(std::string_view code, const bool shift, const bool altgr) const; // "" = none
        _hot _nodiscard std::string_view codeOf(std::string_view character) const; // one UTF-8 character, "" = none
        void clear(void);

        // ------------ Function ---------- //
        /* setter */
        _cold inline void setName(std::string name) {this->_name = std::move(name);};

        /* getter */
        _cold _nodiscard inline const std::string& name(void) const                {return this->_name;};
        _hot _nodiscard inline bool isLoaded(void) const                           {return !this->_keys.empty();};
        void addDead(const std::uint32_t keysym, const x::desktop::LayoutKey& key) {this->_dead.try_emplace(keysym, key);}; // the first one is kept
};

} // namespace end

#endif /* X_DESKTOP_LAYOUT_H */
