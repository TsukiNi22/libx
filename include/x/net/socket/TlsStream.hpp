/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file TlsStream.hpp

File Description:
##  Mutual TLS 1.3 without a Loop: blocking, each call with a timeout, the peer pinned
\**************************************************************/

#ifndef X_NET_TLSSTREAM_H
    #define X_NET_TLSSTREAM_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _hot, _nodiscard
    #include "Socket.hpp"                       // x::net::Io
    #include <x/security/tls/Certificate.hpp>   // x::security::Identity
    #include <x/security/crypto/bytes.hpp>      // x::security::Bytes
    #include <string_view>                      // std::string_view
    #include <optional>                         // std::optional
    #include <cstddef>                          // std::size_t
    #include <cstdint>                          // std::uint16_t
    #include <chrono>                           // std::chrono::milliseconds
    #include <memory>                           // std::unique_ptr
    #include <vector>                           // std::vector
    #include <string>                           // std::string

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// One connected side, after its handshake. Both sides showed a certificate: peer() tells whose
// One thread at a time for one stream
class TlsStream {
    // xstyle: ignore-next 1 CPP-ACCESS-ORDER (the source builds it, declared public)
    public:
        struct Impl;

        // ---------- Pre-Function -------- //
        // false: the other side is gone or did not take it all in time
        _hot _nodiscard bool send(std::string_view bytes, const std::chrono::milliseconds timeout);
        // Appends what arrived, waits at most `timeout` for it; false: closed
        _hot _nodiscard bool receive(std::string& out, const std::chrono::milliseconds timeout);
        // Full duplex from one thread, where two sides blocked in send() would stall. queue() never waits: the
        // bytes are kept until written, by receive(), pump() or send(). false: closed, or `limit` bytes or more
        // already wait and nothing is taken. Loop: poll fd() to read, and to write while queued() is not 0
        _hot _nodiscard bool queue(std::string_view bytes, const std::size_t limit);
        _hot _nodiscard x::net::Io pump(void); // writes what goes now. Done: nothing waits, Later, Gone: closed
        _nodiscard std::size_t queued(void) const; // encrypted bytes not written yet
        _nodiscard const x::security::Bytes& peer(void) const; // fingerprint of its certificate
        _nodiscard std::vector<std::string> peerChain(void) const; // PEM of what it showed, its leaf first
        _nodiscard int fd(void) const; // for a poll; receive(out, 0ms) may hold bytes without the fd being readable
        _nodiscard const std::string& address(void) const; // of the other side, numeric
        // Of a stream from TlsListener::take(), called until Done or Gone (failed, closed, no certificate).
        // Later: not finished within `timeout`. Nothing is sent nor received before Done
        _nodiscard x::net::Io handshake(const std::chrono::milliseconds timeout);
        void close(void);

        // ------------ Operator ---------- //
        TlsStream& operator=(TlsStream&& other) noexcept;

        // ---------- Constructor --------- //
        explicit TlsStream(std::unique_ptr<Impl> impl);
        TlsStream(TlsStream&& other) noexcept;

        // ----------- Destructor --------- //
        ~TlsStream();

    private:
        std::unique_ptr<Impl> _impl;
};

/*
 * The listening side. Every client must show a certificate, any of them is accepted: compare peer() with the
 * known ones, an unknown one goes to the pairing and nowhere else
*/
class TlsListener {
    // xstyle: ignore-next 1 CPP-ACCESS-ORDER (the source builds it, declared public)
    public:
        struct Impl;

        // ---------- Pre-Function -------- //
        // nullopt: nobody came, or the handshake failed within `timeout`
        _nodiscard std::optional<x::net::TlsStream> accept(const std::chrono::milliseconds timeout);
        // Somebody came, the handshake not started: handshake() first, on any thread, so that a slow client
        // does not hold the others. nullopt: nobody within `timeout`
        _nodiscard std::optional<x::net::TlsStream> take(const std::chrono::milliseconds timeout);
        // Another certificate for those who come from now on, the port unchanged. throws Encryption
        void renew(const x::security::Identity& mine);
        _nodiscard std::uint16_t port(void) const; // the one bound, when 0 was asked
        _nodiscard int fd(void) const;

        // ---------- Constructor --------- //
        TlsListener(const std::string& address, const std::uint16_t port, const x::security::Identity& mine); // throws SocketInit, Encryption

        // ----------- Destructor --------- //
        ~TlsListener();

    private:
        std::unique_ptr<Impl> _impl;
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// nullopt and `error`: not reached, handshake failed, or the fingerprint of the server is not `pin`
_nodiscard std::optional<x::net::TlsStream> connect_tls(const std::string& host, const std::uint16_t port, const x::security::Identity& mine,
    std::string_view pin, const std::chrono::milliseconds timeout, std::string& error);
// No pin: the caller checks peerChain() before it sends or trusts anything
_nodiscard std::optional<x::net::TlsStream> connect_tls_unpinned(const std::string& host, const std::uint16_t port, const x::security::Identity& mine,
    const std::chrono::milliseconds timeout, std::string& error);

} // namespace end

#endif /* X_NET_TLSSTREAM_H */
