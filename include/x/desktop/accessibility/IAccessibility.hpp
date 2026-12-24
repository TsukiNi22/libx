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
##  @file IAccessibility.hpp

File Description:
##  Text and controls of a window: AT-SPI, UI Automation
\**************************************************************/

#ifndef X_DESKTOP_IACCESSIBILITY_H
    #define X_DESKTOP_IACCESSIBILITY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "../window/IWindows.hpp" // x::desktop::ShellExtension
    #include "../geometry.hpp"        // x::desktop::Rect
    #include "../session.hpp"         // x::desktop::Session
    #include <string_view>            // std::string_view
    #include <cstdint>                // std::uint64_t
    #include <cstddef>                // std::size_t
    #include <memory>                 // std::unique_ptr
    #include <string>                 // std::string
    #include <vector>                 // std::vector

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Element {
    std::string ref; // given back to press(), valid while the window keeps the control
    std::string role; // "button", "link", "textbox", "checkbox", "heading", "text"...
    std::string name;
    std::string value;
    x::desktop::Rect frame; // desktop pixels, empty: not shown
    bool focused = false;
    bool enabled = true;
    bool secret = false; // a password field: its value is never read
    int depth = 0;
};

struct ReadOptions {
    bool interactive = false; // the controls only
    std::size_t limit = 500; // elements
    int depth = 30;
    std::string words; // only the elements whose name or value holds them, whatever the case, "": all
};

//----------------------------------------------------------------//
/* CLASS */

class IAccessibility {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::vector<x::desktop::Element> read(const std::uint64_t window, const x::desktop::ReadOptions& options) = 0; // WindowInfo::id, 0: the active one
        virtual bool press(std::string_view ref) = 0;
        virtual bool setValue(std::string_view ref, std::string_view text) = 0;
        virtual bool focus(std::string_view ref) = 0;
        _nodiscard virtual std::string name(void) const = 0; // "at-spi", "uia"
        _nodiscard virtual std::string error(void) const = 0; // of the last call, "" = none

        // ----------- Destructor --------- //
        virtual ~IAccessibility() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/*
 * nullptr: none. shell: GNOME, what gives the windows. Without their list only the window 0 (the active one) is read,
 * on Wayland the frames of its elements empty
*/
_nodiscard std::unique_ptr<x::desktop::IAccessibility> create_accessibility(const x::desktop::Session& session, std::string& error,
    const x::desktop::ShellExtension& shell = {});

} // namespace end

#endif /* X_DESKTOP_IACCESSIBILITY_H */
