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
##  @file TlsStream.cpp

File Description:
##  Mutual TLS between two programs, without a Loop: blocking with timeouts
\**************************************************************/

#define _Exception
#define _Attribute
#define _Platform
#include <utils/utils.hpp>
#include "x/security/crypto/hash.hpp"
#include "x/security/tls/Session.hpp"
#include "x/net/socket/TlsStream.hpp"
#include "x/security/tls/policy.hpp"
#include "x/net/platform/system.hpp"
#include "x/net/socket/Socket.hpp"
#include <algorithm>
#include <climits>
#include <memory>

//----------------------------------------------------------------//
/* DEFINE */
#define X_TLS_CLOSE std::chrono::milliseconds{100} // left to say goodbye, or why a handshake failed

struct x::net::TlsStream::Impl {
    x::net::Socket socket;
    x::security::Session session;
    x::security::Bytes peer;
    std::string pending; // received, not asked yet
    std::string wire; // to write on the network
    bool closed = false; // nothing more will arrive
    std::string from{}; // address of the other side
    std::shared_ptr<const x::security::Context> context{}; // of the listener, kept while the handshake may use it
};

struct x::net::TlsListener::Impl {
    std::shared_ptr<const x::security::Context> context;
    x::net::Socket socket;
};

// false: nothing before the deadline
_nodiscard static bool ready(const int fd, const short events, const std::chrono::steady_clock::time_point deadline)
{
    while (true) {
        const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
        pollfd entry = {};

        entry.fd = fd;
        entry.events = events;

        const int result = utils::platform::poll(&entry, 1, static_cast<int>(std::clamp<long long>(left.count(), 0, INT_MAX)));

        // Below 0: interrupted by a signal
        if (result >= 0) return result > 0;
        if (left.count() <= 0) return false;
    }
}

// What goes now, without waiting. false: the other side is gone
_nodiscard static bool write_now(x::net::TlsStream::Impl& tls)
{
    tls.wire += tls.session.take();
    while (!tls.wire.empty()) {
        std::size_t written = 0;
        const x::net::Io result = tls.socket.write(tls.wire, written);

        tls.wire.erase(0, written);
        if (result == x::net::Io::Gone) return false;
        if (result == x::net::Io::Later) break;
    }
    return true;
}

// What the session has to say, all of it
_nodiscard static bool flush(x::net::TlsStream::Impl& tls, const std::chrono::steady_clock::time_point deadline)
{
    tls.wire += tls.session.take();
    while (!tls.wire.empty()) {
        std::size_t written = 0;
        const x::net::Io result = tls.socket.write(tls.wire, written);

        tls.wire.erase(0, written);
        if (result == x::net::Io::Gone) return false;
        if (!tls.wire.empty() && !ready(tls.socket.fd(), POLLOUT, deadline)) return false;
    }
    return true;
}

// Stops at the end of the handshake, its last bytes not sent: the caller looks at the certificate first
_nodiscard static x::net::Io advance(x::net::TlsStream::Impl& tls, const std::chrono::steady_clock::time_point deadline, std::string& error)
{
    while (!tls.session.established()) {
        std::string received;

        const bool sent = flush(tls, deadline);

        if (!sent || !ready(tls.socket.fd(), POLLIN, deadline)) {
            error = "no TLS answer in time";
            return sent ? x::net::Io::Later : x::net::Io::Gone;
        }

        const x::net::Io result = tls.socket.read(received);

        if (result == x::net::Io::Later) continue;
        if (result == x::net::Io::Gone) {
            error = "closed during the TLS handshake";
            return x::net::Io::Gone;
        }
        if (tls.session.feed(received, tls.pending)) continue;
        if (tls.session.established()) {
            tls.closed = true; // done, then closed in the same bytes
            break;
        }
        (void)flush(tls, std::chrono::steady_clock::now() + X_TLS_CLOSE); // the alert
        error = tls.session.error().empty() ? "closed during the TLS handshake" : tls.session.error();
        return x::net::Io::Gone;
    }
    tls.peer = tls.session.peerFingerprint();
    return x::net::Io::Done;
}

_hot _nodiscard bool x::net::TlsStream::send(std::string_view bytes, const std::chrono::milliseconds timeout)
{
    Impl& tls = *this->_impl;
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;

    if (!tls.socket.valid() || !tls.session.send(bytes)) return false;
    if (flush(tls, deadline)) return true;
    tls.socket.close(); // a part may be gone: nothing sound can follow
    tls.closed = true;
    return false;
}

_hot _nodiscard bool x::net::TlsStream::receive(std::string& out, const std::chrono::milliseconds timeout)
{
    Impl& tls = *this->_impl;
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;

    // A record may arrive in pieces: waits until something is clear or the time is up
    while (tls.pending.empty() && !tls.closed && tls.socket.valid()) {
        std::string received;

        // What waits to be written goes out while the answer is waited
        const short events = static_cast<short>(tls.wire.empty() ? POLLIN : POLLIN | POLLOUT);

        if (!ready(tls.socket.fd(), events, deadline)) return true;
        (void)write_now(tls); // a side gone is told by the read

        const x::net::Io result = tls.socket.read(received);

        if (result == x::net::Io::Gone || (result == x::net::Io::Done && !tls.session.feed(received, tls.pending))) tls.closed = true;
        (void)write_now(tls);
        if (std::chrono::steady_clock::now() >= deadline) break;
    }
    if (tls.pending.empty()) return !tls.closed && tls.socket.valid();
    out += tls.pending;
    tls.pending.clear();
    return true;
}

_hot _nodiscard bool x::net::TlsStream::queue(std::string_view bytes, const std::size_t limit)
{
    Impl& tls = *this->_impl;

    if (!tls.socket.valid() || tls.wire.size() >= limit || !tls.session.send(bytes)) return false;
    if (write_now(tls)) return true;
    tls.socket.close();
    tls.closed = true;
    return false;
}

_hot _nodiscard x::net::Io x::net::TlsStream::pump(void)
{
    Impl& tls = *this->_impl;

    if (!tls.socket.valid()) return x::net::Io::Gone;
    if (write_now(tls)) return tls.wire.empty() ? x::net::Io::Done : x::net::Io::Later;
    tls.socket.close();
    tls.closed = true;
    return x::net::Io::Gone;
}

_nodiscard std::size_t x::net::TlsStream::queued(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->wire.size();
}

_nodiscard const x::security::Bytes& x::net::TlsStream::peer(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->peer;
}

_nodiscard std::vector<std::string> x::net::TlsStream::peerChain(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->session.peerChain();
}

_nodiscard int x::net::TlsStream::fd(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->socket.fd();
}

_nodiscard const std::string& x::net::TlsStream::address(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->from;
}

_nodiscard x::net::Io x::net::TlsStream::handshake(const std::chrono::milliseconds timeout)
{
    Impl& tls = *this->_impl;
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;
    std::string error;

    if (tls.closed || !tls.socket.valid()) return x::net::Io::Gone;
    try {
        const x::net::Io result = advance(tls, deadline, error);

        if (result != x::net::Io::Done) return result;
        if (tls.peer.empty() || !flush(tls, std::chrono::steady_clock::now() + X_TLS_CLOSE)) return x::net::Io::Gone;
        return x::net::Io::Done;
    } catch (const utils::exception::IException&) {
        return x::net::Io::Gone;
    }
}

void x::net::TlsStream::close(void)
{
    Impl& tls = *this->_impl;

    if (tls.socket.valid()) {
        tls.session.close();
        (void)flush(tls, std::chrono::steady_clock::now() + X_TLS_CLOSE);
        tls.socket.close();
    }
    tls.closed = true;
}

x::net::TlsStream& x::net::TlsStream::operator=(TlsStream&& other) noexcept
{
    if (this == &other) return *this;
    if (this->_impl) this->close();
    this->_impl = std::move(other._impl);
    return *this;
}

x::net::TlsStream::TlsStream(std::unique_ptr<Impl> impl)
: _impl{std::move(impl)}
{ /* Nothing */ }

x::net::TlsStream::TlsStream(TlsStream&& other) noexcept = default;

x::net::TlsStream::~TlsStream()
{
    if (this->_impl) this->close();
}

_nodiscard std::optional<x::net::TlsStream> x::net::TlsListener::take(const std::chrono::milliseconds timeout)
{
    x::net::Peer from;

    if (!ready(this->_impl->socket.fd(), POLLIN, std::chrono::steady_clock::now() + timeout)) return std::nullopt;

    std::optional<x::net::Socket> socket = this->_impl->socket.accept(from);

    if (!socket) return std::nullopt;
    try {
        std::unique_ptr<x::net::TlsStream::Impl> tls = std::make_unique<x::net::TlsStream::Impl>(x::net::TlsStream::Impl{
            std::move(*socket), x::security::Session(*this->_impl->context), {}, {}, {}, false, from.address.text(), this->_impl->context});

        return x::net::TlsStream(std::move(tls));
    } catch (const utils::exception::IException&) {
        return std::nullopt;
    }
}

_nodiscard std::optional<x::net::TlsStream> x::net::TlsListener::accept(const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;
    std::optional<x::net::TlsStream> stream = this->take(timeout);

    if (!stream) return std::nullopt;

    const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());

    if (stream->handshake(std::max(left, std::chrono::milliseconds{0})) != x::net::Io::Done) return std::nullopt;
    return stream;
}

_nodiscard std::uint16_t x::net::TlsListener::port(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->socket.port();
}

_nodiscard int x::net::TlsListener::fd(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->socket.fd();
}

_nodiscard static std::shared_ptr<const x::security::Context> server_context(const x::security::Identity& mine)
{
    x::security::Context context = x::security::Context::server(mine);

    x::security::detail::require_peer_certificate(context);
    return std::make_shared<const x::security::Context>(std::move(context));
}

x::net::TlsListener::TlsListener(const std::string& address, const std::uint16_t port, const x::security::Identity& mine)
: _impl{std::make_unique<Impl>(Impl{server_context(mine), x::net::Socket()})}
{
    this->_impl->socket = x::net::Socket::listen(address, port);
}

void x::net::TlsListener::renew(const x::security::Identity& mine) // xstyle: ignore CPP-SINGLE-STATEMENT (server_context is private to this file)
{
    this->_impl->context = server_context(mine);
}

x::net::TlsListener::~TlsListener() = default;

// No pin: whoever answers, the caller checks who it is before it says anything
_nodiscard static std::optional<x::net::TlsStream> open_tls(const std::string& host, const std::uint16_t port,
    const x::security::Identity& mine, const std::optional<std::string_view> pin, const std::chrono::milliseconds timeout, std::string& error)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;

    error.clear();
    try {
        const x::security::Context context = x::security::Context::client();

        x::security::detail::present_identity(context, mine);

        x::net::Socket socket = x::net::Socket::connect(host, port, timeout);
        std::unique_ptr<x::net::TlsStream::Impl> tls = std::make_unique<x::net::TlsStream::Impl>(x::net::TlsStream::Impl{
            std::move(socket), x::security::Session(context, host), {}, {}, {}, false});

        tls->from = tls->socket.peerAddress();
        if (advance(*tls, deadline, error) != x::net::Io::Done) return std::nullopt;
        // Before our own certificate leaves: a stranger does not learn who called
        if (pin && !x::security::constant_equal(tls->peer, *pin)) {
            error = "the certificate of the server is not the pinned one";
            return std::nullopt;
        }
        if (!flush(*tls, deadline)) {
            error = "no TLS answer in time";
            return std::nullopt;
        }
        return x::net::TlsStream(std::move(tls));
    } catch (const utils::exception::IException& failure) {
        error = failure.info();
        return std::nullopt;
    }
}

_nodiscard std::optional<x::net::TlsStream> x::net::connect_tls(const std::string& host, const std::uint16_t port, // xstyle: ignore CPP-SINGLE-STATEMENT (open_tls is private to this file)
    const x::security::Identity& mine, std::string_view pin, const std::chrono::milliseconds timeout, std::string& error)
{
    return open_tls(host, port, mine, pin, timeout, error);
}

_nodiscard std::optional<x::net::TlsStream> x::net::connect_tls_unpinned(const std::string& host, const std::uint16_t port, // xstyle: ignore CPP-SINGLE-STATEMENT (open_tls is private to this file)
    const x::security::Identity& mine, const std::chrono::milliseconds timeout, std::string& error)
{
    return open_tls(host, port, mine, std::nullopt, timeout, error);
}
