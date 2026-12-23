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
##  @file factory.cpp

File Description:
##  The window backend of a Linux session
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/window/backends.hpp"

//----------------------------------------------------------------//
/* FUNCTION */

std::unique_ptr<x::desktop::IWindows> x::desktop::create_windows(const x::desktop::WindowsOptions& options, std::string& error)
{
    const x::desktop::Session& session = options.session;

    error.clear();
    if (session.display == x::desktop::DisplayServer::X11) return x::desktop::create_x11_windows(error);
    if (session.display != x::desktop::DisplayServer::Wayland) {
        error = "no graphical session";
        return nullptr;
    }

    // Not the X11 list through Xwayland: it would hide every Wayland window
    switch (session.compositor) {
        case x::desktop::Compositor::Sway:     return x::desktop::create_sway_windows(session.socket, error);
        case x::desktop::Compositor::Hyprland: return x::desktop::create_hyprland_windows(session.socket, error);
        case x::desktop::Compositor::Kde:      return x::desktop::create_kwin_windows(error);
        case x::desktop::Compositor::Gnome:    return x::desktop::create_shell_windows(options.shell, error);
        default:
            error = "this Wayland compositor gives no access to its windows";
            return nullptr;
    }
}
