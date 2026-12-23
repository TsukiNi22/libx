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
##  @file interfaces.hpp

File Description:
##  Network interfaces of the machine
\**************************************************************/

#ifndef X_NET_INTERFACES_H
    #define X_NET_INTERFACES_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "IpAddress.hpp"    // x::net::IpAddress
    #include <optional>         // std::optional
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Interface {
    std::string name;
    x::net::IpAddress address;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::vector<x::net::Interface> interfaces(void); // every address of the interfaces up
_nodiscard std::vector<x::net::Interface> lan_interfaces(const std::vector<x::net::Interface>& all); // IPv4, without loopback, tailnet and container bridges
_nodiscard std::optional<x::net::IpAddress> tailscale_address(const std::vector<x::net::Interface>& all); // IPv4 of the tailnet

} // namespace end

#endif /* X_NET_INTERFACES_H */
