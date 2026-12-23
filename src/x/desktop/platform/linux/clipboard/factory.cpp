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
##  The clipboard backend of a Linux session
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/clipboard/backends.hpp"

//----------------------------------------------------------------//
/* FUNCTION */

std::unique_ptr<x::desktop::IClipboard> x::desktop::create_clipboard(const x::desktop::ClipboardOptions& options, std::string& error)
{
    const x::desktop::Session& session = options.session;
    std::unique_ptr<x::desktop::IClipboard> clipboard;
    std::string refused;

    error.clear();
    if (session.display == x::desktop::DisplayServer::None) {
        error = "no graphical session";
        return nullptr;
    }

    // X11 first, also through Xwayland: told of the changes, and no window flashes to read
    if (session.display == x::desktop::DisplayServer::X11 || session.xwayland) {
        clipboard = x::desktop::create_x11_clipboard(options, refused);
        if (clipboard) return clipboard;
        error = "x11: " + refused;
    }
    if (session.display == x::desktop::DisplayServer::Wayland) {
        clipboard = x::desktop::create_wl_clipboard(options, refused);
        if (clipboard) {
            error.clear();
            return clipboard;
        }
        error += (error.empty() ? "" : "; ") + refused;
    }
    return nullptr;
}
