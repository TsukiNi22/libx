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
##  @file Exposure.hpp

File Description:
##  Reachability of a host while it shares: LAN, Tailscale, UPnP, relays
\**************************************************************/

#ifndef X_NET_EXPOSURE_H
    #define X_NET_EXPOSURE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _cold, _nodiscard
    #include "../loop/Loop.hpp"                 // x::net::Loop
    #include "Endpoint.hpp"                     // x::net::Exposing, Endpoint, Tailnet
    #include <x/security/tls/Certificate.hpp>   // x::security::Identity
    #include <filesystem>                       // std::filesystem::path
    #include <functional>                       // std::function
    #include <optional>                         // std::optional
    #include <cstdint>                          // std::uint16_t
    #include <memory>                           // std::shared_ptr
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct ExposureOptions {
    std::string app; // of the router mapping and of the messages
    x::net::Exposing mode = x::net::Exposing::Lan;
    std::uint16_t port = 0; // of the server
    std::string publicHost; // Manual
    std::filesystem::path data; // tailnet certificates in <data>/tailscale
};

struct TailnetCertificate {
    std::string name; // served to the clients asking it (x::security::Context::setNamed)
    x::security::Identity identity;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * The tools run beside the loop and never block it. A missing one is told by status(). The interfaces and
 * the tailnet are looked at again every 30 s. Getters may be called from any thread
*/
class Exposure {
    private:
        struct Impl;
        std::shared_ptr<Impl> _impl;

    public:
        // ---------- Pre-Function -------- //
        void start(const x::net::ExposureOptions& options); // stops what was running
        void stop(void); // tunnel stopped, router mapping removed
        _nodiscard std::vector<x::net::Endpoint> endpoints(void) const;
        _nodiscard std::string status(void) const; // human readable state
        _nodiscard x::net::Tailnet tailnet(void) const;
        _nodiscard std::optional<x::net::TailnetCertificate> certificate(void) const;
        _nodiscard std::string refusalOf(const x::net::IpAddress& peer) const; // "" = accepted by the mode

        /* callbacks: run on the loop, set before start() */
        void onChanged(std::function<void(void)> callback); // endpoints or status
        void onCertificate(std::function<void(void)> callback); // loaded, renewed or dropped

        // ---------- Constructor --------- //
        explicit Exposure(x::net::Loop& loop);

        // ----------- Destructor --------- //
        ~Exposure();
};

} // namespace end

#endif /* X_NET_EXPOSURE_H */
