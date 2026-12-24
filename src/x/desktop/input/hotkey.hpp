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
##  @file hotkey.hpp

File Description:
##  What the HotKey backends share: the combination and the presses in a row
\**************************************************************/

// xstyle: ignore-next 2 CPP-GUARD-NAME (another header has this file name, the guards must differ)
#ifndef X_DESKTOP_HOTKEYPARSE_H
    #define X_DESKTOP_HOTKEYPARSE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>            // _cold, _nodiscard
    #include "x/desktop/input/HotKey.hpp" // x::desktop::HotKey
    #include <string_view>                // std::string_view
    #include <optional>                   // std::optional
    #include <cstdint>                    // std::uint32_t
    #include <thread>                     // std::jthread
    #include <chrono>                     // std::chrono::steady_clock
    #include <string>                     // std::string

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

struct KeyCombination {
    bool ctrl = false;
    bool alt = false;
    bool shift = false;
    bool super = false;
    std::string key; // X keysym name: "BackSpace", "k", "F5"
    std::string label; // as written for the user: "Backspace", "K", "F5"
    std::uint32_t virtualKey = 0; // of Windows
};

//----------------------------------------------------------------//
/* CLASS */

// Presses less than 600 ms apart
class PressCounter {
    private:
        std::chrono::steady_clock::time_point _last;
        int _count = 0;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard int press(const std::chrono::steady_clock::time_point at); // 1, then 2...
};

// A HotKey that is its listening thread, which may destroy it from the function it calls
class ThreadedHotKey final: public x::desktop::HotKey {
    private:
        const std::string _combination;
        std::jthread _thread; // owns what it uses

    public:
        // ------------ Function ---------- //
        _nodiscard std::string combination(void) const override {return this->_combination;};

        // ---------- Constructor --------- //
        ThreadedHotKey(std::string combination, std::jthread thread): _combination{std::move(combination)}, _thread{std::move(thread)} { /* Nothing */ };

        // ----------- Destructor --------- //
        ~ThreadedHotKey() override;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * "Super+Backspace", "ctrl + alt + k": modifiers (Ctrl, Alt, Shift, Super) then one key. A key that types needs
 * Ctrl, Alt or Super, not to take it from every application. nullopt: not understood (error says why)
*/
_cold _nodiscard std::optional<x::desktop::KeyCombination> parse_combination(std::string_view text, std::string& error);

_cold _nodiscard std::string combination_text(const x::desktop::KeyCombination& combination); // "Ctrl+Alt+K"
_cold _nodiscard std::string portal_trigger(const x::desktop::KeyCombination& combination); // XDG: "CTRL+ALT+k"

} // namespace end

#endif /* X_DESKTOP_HOTKEYPARSE_H */
