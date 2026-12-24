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
##  The input backend of a Linux session
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/input/backends.hpp"
#include "x/desktop/hidden/mark.hpp"

//----------------------------------------------------------------//
/* FUNCTION */

std::unique_ptr<x::desktop::IInjector> x::desktop::create_injector(const x::desktop::InjectorOptions& options, std::string& error)
{
    std::unique_ptr<x::desktop::IInjector> injector;
    std::string refused;
    std::string tried;

    error.clear();
    if (options.session.display == x::desktop::DisplayServer::None) {
        error = "no graphical session";
        return nullptr;
    }
    // uinput and XTest of the user go to the real desktop, never to a hidden one
    if (x::desktop::is_hidden_session(options.session)) {
        error = "a hidden desktop: use HiddenDesktop::injector()";
        return nullptr;
    }

    // X11: XTest needs no right and follows the layout of the server. Wayland: only the kernel devices
    if (options.session.display == x::desktop::DisplayServer::X11) {
        injector = x::desktop::create_xtest_injector(options, refused);
        if (injector) return injector;
        tried = "xtest: " + refused + "; uinput: ";
    }
    injector = x::desktop::create_uinput_injector(options, refused);
    if (!injector) error = tried + refused;
    return injector;
}
