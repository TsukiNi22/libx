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
##  @file session.cpp

File Description:
##  Desktop session read from the environment
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/session.hpp"

//----------------------------------------------------------------//
/* TOOLS */

// XDG_CURRENT_DESKTOP is a list: "ubuntu:GNOME", "KDE"
_cold static bool lists(const std::string& desktops, const std::string& wanted)
{
    return (":" + desktops + ":").find(":" + wanted + ":") != std::string::npos;
}

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::Session x::desktop::detect_session(const x::desktop::Environment& environment)
{
    x::desktop::Session session;
    const std::optional<std::string> sway = environment("SWAYSOCK");
    const std::optional<std::string> hyprland = environment("HYPRLAND_INSTANCE_SIGNATURE");
    const std::string desktops = environment("XDG_CURRENT_DESKTOP").value_or("");
    const bool wayland = environment("WAYLAND_DISPLAY") || environment("XDG_SESSION_TYPE") == std::optional<std::string>("wayland");
    const bool x11 = environment("DISPLAY").has_value();

    if (wayland) session.display = x::desktop::DisplayServer::Wayland;
    else if (x11) session.display = x::desktop::DisplayServer::X11;
    session.xwayland = wayland && x11;

    // The compositors with their own socket first: XDG_CURRENT_DESKTOP may be inherited from a login screen
    if (wayland && sway) {
        session.compositor = x::desktop::Compositor::Sway;
        session.socket = *sway;
    } else if (wayland && hyprland) {
        session.compositor = x::desktop::Compositor::Hyprland;
        session.socket = environment("XDG_RUNTIME_DIR").value_or("/tmp") + "/hypr/" + *hyprland + "/.socket.sock";
    } else if (lists(desktops, "GNOME")) {
        session.compositor = x::desktop::Compositor::Gnome;
    } else if (lists(desktops, "KDE")) {
        session.compositor = x::desktop::Compositor::Kde;
    }
    return session;
}
