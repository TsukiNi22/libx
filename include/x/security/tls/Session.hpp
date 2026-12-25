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
##  @file Session.hpp

File Description:
##  One TLS connection over memory, the caller moving the bytes of the network
\**************************************************************/

#ifndef X_SECURITY_SESSION_H
    #define X_SECURITY_SESSION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _hot, _nodiscard
    #include "../crypto/bytes.hpp"  // x::security::Bytes
    #include "Context.hpp"          // x::security::Context
    #include <string_view>          // std::string_view
    #include <memory>               // std::unique_ptr
    #include <vector>               // std::vector
    #include <string>               // std::string

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * network bytes -> feed() -> plain bytes
 * plain bytes -> send() -> take() -> network bytes
 * After every call take() may hold bytes to write (handshake, alerts)
*/
class Session {
    private:
        struct Impl;
        std::unique_ptr<Impl> _impl;

    public:
        // ---------- Pre-Function -------- //
        /* traffic */
        _hot bool feed(std::string_view network, std::string& plain); // false: TLS error or closed by the peer
        _hot bool send(std::string_view plain); // kept until the handshake is done
        _hot _nodiscard std::string take(void); // to write on the network
        void close(void); // close_notify

        /* state */
        _nodiscard bool established(void) const;
        _nodiscard const std::string& error(void) const; // "" = none
        _nodiscard x::security::Bytes peerFingerprint(void) const; // sha256 of the certificate of the peer, empty: none
        _nodiscard std::vector<std::string> peerChain(void) const; // PEM of what the peer showed, its leaf first
        _nodiscard std::string group(void) const; // key exchange negotiated, "" before the handshake
        _nodiscard std::string serverName(void) const; // name asked by the client (SNI)

        // ------------ Operator ---------- //
        Session& operator=(Session&& other) noexcept;

        // ---------- Constructor --------- //
        // A client starts its handshake at once: take() holds the ClientHello. serverName: SNI sent ("" = none)
        // With a web() context it is also checked against the certificate; an IP address is not sent as SNI
        explicit Session(const x::security::Context& context, std::string_view serverName = "");
        Session(Session&& other) noexcept;

        // ----------- Destructor --------- //
        ~Session();
};

} // namespace end

#endif /* X_SECURITY_SESSION_H */
