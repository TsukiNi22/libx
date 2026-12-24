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
##  @file portal.hpp

File Description:
##  Requests of xdg-desktop-portal: the call, then its Response signal
\**************************************************************/

#ifndef X_DESKTOP_PORTAL_H
    #define X_DESKTOP_PORTAL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _cold, _nodiscard
    #include "x/desktop/platform/linux/dbus.hpp" // x::desktop::SessionBus, x::desktop::BusValue
    #include <optional>                          // std::optional
    #include <cstdint>                           // std::uint32_t
    #include <chrono>                            // std::chrono::milliseconds
    #include <string>                            // std::string
    #include <vector>                            // std::vector
    //----------------------------------------------------------------//
    /* DEFINE */
    #define PORTAL_SERVICE "org.freedesktop.portal.Desktop"
    #define PORTAL_PATH "/org/freedesktop/portal/desktop"

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

_cold _nodiscard std::string portal_token(void); // a new handle or session token
_cold _nodiscard std::uint32_t portal_version(x::desktop::SessionBus& bus, const std::string& interface); // 0: not there

/*
 * arguments: those before the options, which are always the last one of a portal method. The results of the
 * request (an a{sv}), nullopt: refused, cancelled by the user or not answered in time (error says which)
*/
_cold _nodiscard std::optional<x::desktop::BusValue> portal_request(x::desktop::SessionBus& bus, const std::string& interface, const std::string& member,
    std::vector<x::desktop::BusArgument> arguments, x::desktop::BusOptions options, const std::chrono::milliseconds wait, std::string& error);

} // namespace end

#endif /* X_DESKTOP_PORTAL_H */
