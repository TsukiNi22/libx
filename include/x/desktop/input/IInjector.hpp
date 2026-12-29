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
##  @file IInjector.hpp

File Description:
##  Mouse and keyboard injection (uinput, XTest, SendInput, CGEvent)
\**************************************************************/

#ifndef X_DESKTOP_IINJECTOR_H
    #define X_DESKTOP_IINJECTOR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _cold, _nodiscard
    #include "../geometry.hpp"  // x::desktop::Size
    #include "../session.hpp"   // x::desktop::Session
    #include "keymap.hpp"       // x::desktop::LockKeys
    #include <string_view>      // std::string_view
    #include <chrono>           // std::chrono::milliseconds
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class MouseButton {
    Left, // values shared with the protocols of the applications
    Middle,
    Right,
    Back,
    Forward,
};

enum class PointerArea {
    Desktop, // every monitor
    Primary, // the primary monitor only
};

//----------------------------------------------------------------//
/* STRUCT */
struct InjectorOptions {
    x::desktop::Size screen; // coordinate space of mouseMove()
    std::string name = "libx"; // of the virtual devices: "<name> virtual pointer"
    std::string hint = ""; // added to the error when /dev/uinput is refused, ex: the command giving the right
    x::desktop::PointerArea area = x::desktop::PointerArea::Desktop; // what `screen` covers (Windows)
    std::chrono::milliseconds pace{5}; // uinput: one character per slot, a reader drops what comes faster
    x::desktop::Session session = x::desktop::current_session();
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Coordinates are pixels of InjectorOptions::screen
 * Keys are the KeyboardEvent.code names (keymap.hpp)
 * releaseAll() is called when a controller stops (no stuck key), and by the destructor
*/
class IInjector {
    public:
        // ---------- Pre-Function -------- //
        _hot virtual void mouseMove(const int x, const int y) = 0;
        _hot virtual void mouseButton(const x::desktop::MouseButton button, const bool down) = 0;
        _hot virtual void mouseWheel(const int dx, const int dy) = 0; // 1/120 of a notch, +dy up, +dx left
        _hot virtual void key(std::string_view code, const bool down) = 0;
        _hot virtual void text(std::string_view text) = 0; // UTF-8, whatever the layout
        _cold virtual void releaseAll(void) = 0;
        _cold _nodiscard virtual std::string name(void) const = 0; // "uinput", "xtest", "sendinput", "cgevent"
        _cold _nodiscard virtual std::string error(void) const = 0; // last failed write, or text() not typed whole, "" = none

        // ------------ Function ---------- //
        /* layout of the session, "" = unknown */
        _hot _nodiscard virtual inline std::string characterOf(std::string_view code, const bool shift, const bool altgr) const {(void)code; (void)shift; (void)altgr; return "";};
        _hot _nodiscard virtual inline std::string codeOf(std::string_view character) const                                     {(void)character; return "";};

        /* locks */
        _cold _nodiscard virtual inline x::desktop::LockKeys lockKeys(void) const {return x::desktop::LockKeys{};};

        /* stop */
        // Keys released, then everything refused until lifted. false: this injector cannot be frozen
        _cold virtual inline bool freeze(const bool frozen)                       {(void)frozen; return false;};

        // ----------- Destructor --------- //
        virtual ~IInjector() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// The best backend of the session, started. nullptr: none works (error says why)
_cold _nodiscard std::unique_ptr<x::desktop::IInjector> create_injector(const x::desktop::InjectorOptions& options, std::string& error);

} // namespace end

#endif /* X_DESKTOP_IINJECTOR_H */
