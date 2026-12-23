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
##  @file Beacon.hpp

File Description:
##  LAN discovery: UDP broadcast announces and their scan
\**************************************************************/

#ifndef X_NET_BEACON_H
    #define X_NET_BEACON_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _cold, _nodiscard
    #include "../socket/IpAddress.hpp"      // x::net::IpAddress
    #include "../socket/Socket.hpp"         // x::net::Socket
    #include "../loop/Loop.hpp"             // x::net::Loop
    #include <x/app/settings/access.hpp>    // x::app::Value
    #include <string_view>                  // std::string_view
    #include <optional>                     // std::optional
    #include <cstdint>                      // std::uint16_t
    #include <chrono>                       // std::chrono::milliseconds
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// Datagram: {"<app>": version, "name", "port", "fp", ...extra}
struct Announce {
    std::string app;
    int version = 1; // of the protocol of the application
    std::string name; // host name
    std::uint16_t port = 0; // of its server
    std::string fingerprint; // short fingerprint (checked against the screen of the host)
    x::app::Value extra = x::app::Value::object(); // more keys of the application
};

struct Discovered {
    std::string name;
    std::string host; // address the datagram came from
    std::uint16_t port = 0;
    std::string fingerprint;
    x::app::Value extra;
};

//----------------------------------------------------------------//
/* CLASS */

class Beacon {
    private:
        x::net::Loop& _loop;
        x::net::Socket _socket;
        std::size_t _timer = 0;
        bool _running = false;

    public:
        // ---------- Pre-Function -------- //
        // Sent at once, then every period. Throws SocketInit
        void start(const x::net::Announce& announce, const std::uint16_t udpPort, const std::chrono::milliseconds period = std::chrono::seconds(2), const std::string& target = "255.255.255.255");
        void stop(void);

        // ---------- Constructor --------- //
        explicit Beacon(x::net::Loop& loop): _loop{loop} { /* Nothing */ };

        // ----------- Destructor --------- //
        ~Beacon();
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string announcement(const x::net::Announce& announce);
// nullopt: not an announce of this application and version
_nodiscard std::optional<x::net::Discovered> parse_announcement(std::string_view app, const int version, std::string_view data, std::string_view from);
// Blocks for `duration`. One entry per host and port, 256 at most
_cold _nodiscard std::vector<x::net::Discovered> scan(std::string_view app, const int version, const std::uint16_t udpPort, const std::chrono::milliseconds duration = std::chrono::milliseconds(2500));

} // namespace end

#endif /* X_NET_BEACON_H */
