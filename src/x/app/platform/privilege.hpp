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
    #include <filesystem>                    // std::filesystem::path
    #include <optional>                      // std::optional
    #include <string>                        // std::string
    #include <vector>                        // std::vector

// Internal: what differs between the systems (platform/linux, platform/windows)
namespace x::app::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard bool elevated(void);
_nodiscard std::optional<x::app::Elevation> elevation(void);
// Its real path when no one but root can put another program there. Throws InvalidArgument (Windows: InvalidAction)
_nodiscard std::filesystem::path trusted_program(const std::filesystem::path& program);
_nodiscard x::app::PrivilegedResult run_uac(const std::vector<std::string>& command); // InvalidAction out of Windows

} // namespace end

#endif /* X_APP_PLATFORM_PRIVILEGE_H */
