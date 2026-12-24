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
##  @file Endpoint.hpp

File Description:
##  Ways to reach a host and who each one lets in
\**************************************************************/

#ifndef X_NET_ENDPOINT_H
    #define X_NET_ENDPOINT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../socket/interfaces.hpp" // x::net::Interface
    #include "../socket/IpAddress.hpp"  // x::net::IpAddress
    #include "tailscale.hpp"            // x::net::Tailnet
    #include <string_view>              // std::string_view
    #include <optional>                 // std::optional
    #include <cstdint>                  // std::uint16_t
    #include <string>                   // std::string
    #include <vector>                   // std::vector

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* ENUM */
// Values of the "exposure" setting: lan, tailscale, upnp, bore, cloudflared, ngrok, manual
enum class Exposing {
    Lan,         // every local interface, LAN discovery
    Tailscale,   // the tailnet address (end to end, WireGuard and TLS)
    Upnp,        // port opened on the router with upnpc, public address
    Bore,        // tcp relay bore.pub (TLS end to end)
    Cloudflared, // https relay trycloudflare.com (the relay terminates the outer TLS)
    Ngrok,       // tcp relay ngrok (TLS end to end, account needed)
    Manual,      // port forwarded by hand, public address given in the settings
    Ssh,         // tunnel to a machine of the user (ssh, ExposureOptions::sshHost)
    Relay,       // a relay of the user, its address given in the settings
};

//----------------------------------------------------------------//
/* STRUCT */
struct Endpoint {
    std::string label; // "LAN", "Tailscale", "bore.pub"...
    std::string reach; // who can use it, in plain words
    std::string url; // https://host:port (browser): the name when it has a valid certificate or resolves, else the address
    std::string host; // name or address for the native clients
    std::string ip; // numeric address behind host ("" = host is already one)
    std::uint16_t port = 0;
    bool endToEnd = true; // false: the relay sees the traffic
};

// What the endpoints are computed from
struct Reachability {
    x::net::Exposing mode = x::net::Exposing::Lan;
    std::uint16_t port = 0; // of the server
    std::string publicHost; // Manual
    std::optional<x::net::Endpoint> relay; // found in the output of the tool (UPnP, tunnels)
    x::net::Tailnet tailnet;
    std::string certificateName; // tailnet name with a loaded certificate, "" = none
    std::vector<x::net::Interface> lan;
    std::string mdnsName; // <host>.local when published, "" = none
    std::vector<std::string> mdnsAddresses; // IPv4 of mdnsName
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string_view exposing_name(const x::net::Exposing mode);
_nodiscard std::optional<x::net::Exposing> exposing_from(std::string_view name);
// "" = the mode accepts this peer, else why not
_nodiscard std::string refusal(const x::net::Exposing mode, const x::net::IpAddress& peer);
// The public one of the mode first, then the LAN, then this computer
_nodiscard std::vector<x::net::Endpoint> endpoints(const x::net::Reachability& state);

} // namespace end

#endif /* X_NET_ENDPOINT_H */
