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
##  @file IScreen.hpp

File Description:
##  Pictures of the screen, of a window or of an area
\**************************************************************/

#ifndef X_DESKTOP_ISCREEN_H
    #define X_DESKTOP_ISCREEN_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include "../window/IWindows.hpp" // x::desktop::ShellExtension
    #include "../geometry.hpp"        // x::desktop::Rect
    #include "../session.hpp"         // x::desktop::Session
    #include "Image.hpp"              // x::desktop::Image
    #include <string_view>            // std::string_view
    #include <functional>             // std::function
    #include <optional>               // std::optional
    #include <cstdint>                // std::uint64_t
    #include <memory>                 // std::unique_ptr
    #include <string>                 // std::string
    #include <vector>                 // std::vector

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Monitor {
    std::string name;
    x::desktop::Rect frame; // desktop pixels
    double scale = 1.0;
    bool primary = false;
};

struct ScreenOptions {
    x::desktop::Session session = x::desktop::current_session();
    std::string token; // Wayland: restore token of the portal, "": the user is asked
    std::function<void(std::string_view)> keepToken; // the new token, to give the next time
    std::function<std::vector<x::desktop::Rect>(void)> masks; // painted over before a picture leaves, asked at each one
    x::desktop::ShellExtension shell; // GNOME: what gives the frame of a window, for grabWindow
};

//----------------------------------------------------------------//
/* CLASS */

// One picture on demand, not a stream. Coordinates are desktop pixels
class IScreen {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::vector<x::desktop::Monitor> monitors(void) = 0;
        _nodiscard virtual std::optional<x::desktop::Image> grab(const x::desktop::Rect& area) = 0; // empty area: every monitor
        _nodiscard virtual std::optional<x::desktop::Image> grabWindow(const std::uint64_t id) = 0; // WindowInfo::id
        _nodiscard virtual std::string name(void) const = 0; // "portal", "x11", "wlroots", "win32"
        _nodiscard virtual std::string error(void) const = 0; // of the last picture, "" = none

        // ----------- Destructor --------- //
        virtual ~IScreen() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// nullptr: no picture can be taken here (error says why)
_nodiscard std::unique_ptr<x::desktop::IScreen> create_screen(const x::desktop::ScreenOptions& options, std::string& error);

} // namespace end

#endif /* X_DESKTOP_ISCREEN_H */
