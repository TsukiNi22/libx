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
##  @file backends.hpp

File Description:
##  Screen backends of Linux
\**************************************************************/

#ifndef X_DESKTOP_SCREEN_BACKENDS_H
    #define X_DESKTOP_SCREEN_BACKENDS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _cold, _nodiscard
    #include "x/desktop/platform/linux/dbus.hpp" // x::desktop::BusValue
    #include "x/desktop/screen/camera.hpp"       // x::desktop::ICamera, x::desktop::Monitor
    #include <string_view>                       // std::string_view
    #include <memory>                            // std::unique_ptr
    #include <string>                            // std::string
    #include <vector>                            // std::vector
    #include <map>                               // std::map

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
/* backends, nullptr: error says why */
_cold _nodiscard std::unique_ptr<x::desktop::ICamera> create_x11_camera(const x::desktop::ScreenOptions& options, std::string& error);
// environment: given to grim, the one of a hidden desktop
_cold _nodiscard std::unique_ptr<x::desktop::ICamera> create_wlroots_camera(const x::desktop::ScreenOptions& options,
    const std::map<std::string, std::string>& environment, std::string& error);
_cold _nodiscard std::unique_ptr<x::desktop::ICamera> create_portal_camera(const x::desktop::ScreenOptions& options, std::string& error);

/* what the compositors say about their monitors */
_nodiscard std::vector<x::desktop::Monitor> mutter_monitors(const std::vector<x::desktop::BusValue>& state); // DisplayConfig.GetCurrentState
_nodiscard std::vector<x::desktop::Monitor> sway_monitors(std::string_view json); // GET_OUTPUTS
_nodiscard std::vector<x::desktop::Monitor> hyprland_monitors(std::string_view json); // j/monitors

} // namespace end

#endif /* X_DESKTOP_SCREEN_BACKENDS_H */
