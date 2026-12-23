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
##  @file session.hpp

File Description:
##  Desktop session of the user: display server and compositor, what picks the backends
\**************************************************************/

#ifndef X_DESKTOP_SESSION_H
    #define X_DESKTOP_SESSION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>        // _nodiscard
    #include <x/app/environment.hpp>  // x::app::Environment
    #include <optional>               // std::optional
    #include <string>                 // std::string

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Environment = x::app::Environment;

//----------------------------------------------------------------//
/* ENUM */
enum class DisplayServer {
    None, // no graphical session
    X11,
    Wayland,
    Windows,
    Quartz, // macOS
};

enum class Compositor {
    Unknown,
    Gnome,
    Kde,
    Sway,
    Hyprland,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Session {
    x::desktop::DisplayServer display = x::desktop::DisplayServer::None;
    x::desktop::Compositor compositor = x::desktop::Compositor::Unknown; // Linux only
    bool xwayland = false; // Wayland with an X server beside it (DISPLAY set)
    std::string socket = ""; // IPC socket of Sway or Hyprland
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard x::desktop::Session detect_session(const x::desktop::Environment& environment); // Linux rules
_nodiscard x::desktop::Session current_session(void); // of this computer

} // namespace end

#endif /* X_DESKTOP_SESSION_H */
