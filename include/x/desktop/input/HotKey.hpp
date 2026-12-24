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
##  @file HotKey.hpp

File Description:
##  A key combination taken from every application
\**************************************************************/

#ifndef X_DESKTOP_HOTKEY_H
    #define X_DESKTOP_HOTKEY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "../session.hpp"   // x::desktop::Session
    #include <string_view>      // std::string_view
    #include <functional>       // std::function
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// Held until destroyed
class HotKey {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::string combination(void) const = 0; // as the system keeps it, the user may have changed it

        // ----------- Destructor --------- //
        virtual ~HotKey() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * "Super+Backspace", "Ctrl+Alt+K". `pressed` runs on a thread of the key with the count of presses in a row
 * (less than 600 ms apart: 1, then 2...), also when another application has the keyboard. nullptr: refused or
 * not possible here (error says why)
*/
_nodiscard std::unique_ptr<x::desktop::HotKey> register_hotkey(std::string_view combination, std::function<void(int)> pressed, std::string& error,
    const x::desktop::Session& session = x::desktop::current_session());

} // namespace end

#endif /* X_DESKTOP_HOTKEY_H */
