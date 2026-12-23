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
##  @file privilege.hpp

File Description:
##  Calls of the system behind the privilege helper
\**************************************************************/

#ifndef X_APP_PLATFORM_PRIVILEGE_H
    #define X_APP_PLATFORM_PRIVILEGE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>               // _nodiscard
    #include "x/app/privilege/Privilege.hpp" // x::app::Elevation, x::app::PrivilegedResult
    #include <optional>                      // std::optional
    #include <string>                        // std::string
    #include <vector>                        // std::vector

// Internal: what differs between the systems (platform/linux, platform/windows)
namespace x::app::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard bool elevated(void);
_nodiscard std::optional<x::app::Elevation> elevation(void);
_nodiscard x::app::PrivilegedResult run_uac(const std::vector<std::string>& command); // InvalidAction out of Windows
void close_on_exec(const int fd); // not given to a child, beside what is duplicated for it

} // namespace end

#endif /* X_APP_PLATFORM_PRIVILEGE_H */
