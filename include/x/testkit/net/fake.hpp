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
##  @file fake.hpp

File Description:
##  Fake network of a test: loopback exchanges, fake programs, open ports
\**************************************************************/

#ifndef X_TESTKIT_NET_FAKE_H
    #define X_TESTKIT_NET_FAKE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include <x/testkit/Sandbox.hpp>    // x::testkit::Sandbox
    #include <string_view>              // std::string_view
    #include <functional>               // std::function
    #include <cstdint>                  // std::uint16_t
    #include <chrono>                   // std::chrono::milliseconds
    #include <string>                   // std::string
    #include <vector>                   // std::vector

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
/* exchanges with a server of this computer: the whole answer, until it closes or the delay is over */
_nodiscard std::string exchange(const std::uint16_t port, std::string_view request, const std::chrono::milliseconds timeout = std::chrono::seconds(5));
_nodiscard std::string tls_exchange(const std::uint16_t port, std::string_view request, const std::chrono::milliseconds timeout = std::chrono::seconds(5), std::string_view serverName = "");

/* ports */
_nodiscard bool port_open(const std::string& address, const std::uint16_t port);
// Addresses of this computer, loopback excepted, answering on the port: empty for a server meant to stay local
_nodiscard std::vector<std::string> reachable_from_network(const std::uint16_t port);

/* programs: <sandbox>/bin/<name> running this shell script, the folder put first in PATH (Linux only) */
void fake_program(x::testkit::Sandbox& sandbox, const std::string& name, const std::string& script);

/* time */
_nodiscard bool wait_for(const std::function<bool(void)>& condition, const std::chrono::milliseconds timeout = std::chrono::seconds(5));

} // namespace end

#endif /* X_TESTKIT_NET_FAKE_H */
