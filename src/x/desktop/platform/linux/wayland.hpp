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
##  @file wayland.hpp

File Description:
##  Pointer and keyboard of a wlroots compositor, through its virtual devices
\**************************************************************/

// xstyle: ignore-next 2 CPP-GUARD-NAME (another header has this file name, the guards must differ)
#ifndef X_DESKTOP_WAYLANDINJECTOR_H
    #define X_DESKTOP_WAYLANDINJECTOR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>               // _cold, _nodiscard
    #include "x/desktop/input/IInjector.hpp" // x::desktop::IInjector
    #include "x/desktop/geometry.hpp"        // x::desktop::Size
    #include <memory>                        // std::unique_ptr
    #include <string>                        // std::string

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * Of the compositor listening on `socket` (absolute path), never of the one of the session: made for a hidden
 * desktop. screen: the size of its output. nullptr: error says why
*/
_cold _nodiscard std::unique_ptr<x::desktop::IInjector> create_wayland_injector(const std::string& socket, const x::desktop::Size screen, std::string& error);

} // namespace end

#endif /* X_DESKTOP_WAYLANDINJECTOR_H */
