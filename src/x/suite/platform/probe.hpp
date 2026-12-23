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
##  @file probe.hpp

File Description:
##  Calls of the system behind the status, one version per platform
\**************************************************************/

#ifndef X_SUITE_PROBE_H
    #define X_SUITE_PROBE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/suite/status/Status.hpp" // x::suite::ServiceState
    #include <string>                    // std::string

// Internal: what differs between the systems (platform/linux, platform/windows)
namespace x::suite::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard bool process_running(const std::string& name); // a program of this name, of any user
_nodiscard x::suite::ServiceState service_state(const std::string& name, const std::string& systemctl);

} // namespace end

#endif /* X_SUITE_PROBE_H */
