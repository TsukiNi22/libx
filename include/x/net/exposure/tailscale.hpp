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
##  @file tailscale.hpp

File Description:
##  State of Tailscale, read from its command line
\**************************************************************/

#ifndef X_NET_TAILSCALE_H
    #define X_NET_TAILSCALE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <string>           // std::string

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Tailnet {
    bool up = false; // connected on this computer
    std::string dns; // MagicDNS name of this computer ("pc.tailnet.ts.net", "" = MagicDNS off)
    std::string ip; // tailnet IPv4
    std::string name; // of the tailnet
    bool https = false; // HTTPS certificates enabled (tailscale cert works for dns)
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard x::net::Tailnet parse_tailnet(std::string_view json); // of `tailscale status --json`, broken: down
_nodiscard std::string tailnet_status(const x::net::Tailnet& tailnet, std::string_view certificateName, std::string_view certificateError);
_nodiscard std::string certificate_error(std::string_view output); // of a failed `tailscale cert`, with what to do

} // namespace end

#endif /* X_NET_TAILSCALE_H */
