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
##  @file factory.cpp

File Description:
##  The screen backend of the session
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/screen/backends.hpp"
#include "x/desktop/hidden/mark.hpp"
#include "x/app/doctor/Doctor.hpp"

//----------------------------------------------------------------//
/* TOOLS */

_cold static std::unique_ptr<x::desktop::ICamera> camera_of(const x::desktop::ScreenOptions& options, std::string& error)
{
    if (options.session.display == x::desktop::DisplayServer::X11) return x::desktop::create_x11_camera(options, error);
    if (options.session.display != x::desktop::DisplayServer::Wayland) {
        error = "no graphical session";
        return nullptr;
    }

    // GNOME and KDE only answer to the portal, the others (wlroots) to grim
    const bool portal = options.session.compositor == x::desktop::Compositor::Gnome || options.session.compositor == x::desktop::Compositor::Kde;
    if (!portal && x::app::find_program("grim")) return x::desktop::create_wlroots_camera(options, {}, error);

    std::unique_ptr<x::desktop::ICamera> camera = x::desktop::create_portal_camera(options, error);
    if (!camera && !portal) error += " (or install grim)";
    return camera;
}

//----------------------------------------------------------------//
/* FUNCTION */

std::unique_ptr<x::desktop::IScreen> x::desktop::create_screen(const x::desktop::ScreenOptions& options, std::string& error)
{
    error.clear();
    if (x::desktop::is_hidden_session(options.session)) {
        error = "a hidden desktop: use HiddenDesktop::screen()";
        return nullptr;
    }

    std::unique_ptr<x::desktop::ICamera> camera = camera_of(options, error);
    if (!camera) return nullptr;
    return x::desktop::create_masked_screen(std::move(camera), options.masks);
}
