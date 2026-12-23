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
##  @file ICapture.hpp

File Description:
##  Keys typed anywhere on the desktop, read while the object lives (X11, Windows)
\**************************************************************/

#ifndef X_DESKTOP_ICAPTURE_H
    #define X_DESKTOP_ICAPTURE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _nodiscard
    #include "../session.hpp"   // x::desktop::Session
    #include <optional>         // std::optional
    #include <chrono>           // std::chrono::milliseconds
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// One key pressed, with the modifiers held then
struct CapturedKey {
    std::string code = ""; // KeyboardEvent.code (keymap.hpp), "" = unknown key
    std::string text = ""; // UTF-8 the layout types with shift / AltGr, "" = no character
    bool ctrl = false;
    bool alt = false; // AltGr is not ctrl + alt
    bool shift = false;
    bool meta = false;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Presses only, of every application, passwords included: keep them in memory, never in a log
 * The application keeps its own input: nothing is grabbed or changed
 * The capture stops when the object is destroyed
*/
class ICapture {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::optional<x::desktop::CapturedKey> next(const std::chrono::milliseconds timeout) = 0; // nullopt: none in time, 0 never waits
        _cold _nodiscard virtual std::string error(void) const = 0; // "" = capturing

        // ----------- Destructor --------- //
        virtual ~ICapture() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// nullptr: this session does not give the keys (Wayland, macOS), error says why
_cold _nodiscard std::unique_ptr<x::desktop::ICapture> create_capture(std::string& error, const x::desktop::Session& session = x::desktop::current_session());

} // namespace end

#endif /* X_DESKTOP_ICAPTURE_H */
