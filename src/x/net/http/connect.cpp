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
##  @file connect.cpp

File Description:
##  WebSocket client: connection, certificate pin and upgrade
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/net/socket/IpAddress.hpp"
#include "x/net/http/WebSocket.hpp"
#include <functional>
#include <algorithm>
#include <cctype>

//----------------------------------------------------------------//
/* DEFINE */
#define X_RESPONSE_LIMIT 16384 // bytes of the answer to the upgrade

// One connection attempt: exactly one of the two callbacks runs
struct Attempt {
    x::net::ConnectOptions options;
    std::function<void(std::shared_ptr<x::net::WebSocket>)> onOpen;
    std::function<void(const std::string&)> onError;
    std::string key; // Sec-WebSocket-Key
    std::string buffer;
    std::size_t timer = 0;
    bool done = false;
};

static void fail(x::net::Loop& loop, const std::shared_ptr<Attempt>& attempt, const std::string& reason)
{
    if (attempt->done) return;
    attempt->done = true;
    loop.cancel(attempt->timer);
    attempt->onOpen = nullptr;
    if (attempt->onError) attempt->onError(reason);
    attempt->onError = nullptr;
}

_nodiscard static std::string host_header(const x::net::ConnectOptions& options)
{
    const bool bracket = options.host.find(':') != std::string::npos;

    return (bracket ? "[" + options.host + "]" : options.host) + ":" + std::to_string(options.port);
}

// The status is 101 and the key is answered
_nodiscard static bool accepted(const std::string& head, const std::string& key)
{
    std::string lower = head;
    const std::string expected = x::net::websocket_accept(key);
    const std::size_t at = [&] {
        std::transform(lower.begin(), lower.end(), lower.begin(), [](const unsigned char c) {return static_cast<char>(std::tolower(c));});
        return lower.find("\r\nsec-websocket-accept:");
    }();

    if (!head.starts_with("HTTP/1.1 101") || at == std::string::npos) return false;

    std::size_t start = at + std::string_view("\r\nsec-websocket-accept:").size();

    while (start < head.size() && head[start] == ' ') ++start;
    return head.compare(start, expected.size(), expected) == 0;
}

static void receive(x::net::Loop& loop, const std::shared_ptr<Attempt>& attempt, const std::shared_ptr<x::net::Stream>& stream, std::string_view data)
{
    if (attempt->done) return;
    attempt->buffer.append(data);

    const std::size_t end = attempt->buffer.find("\r\n\r\n");

    if (end == std::string::npos && attempt->buffer.size() <= X_RESPONSE_LIMIT) return;
    if (end == std::string::npos || !accepted(attempt->buffer.substr(0, end + 2), attempt->key)) {
        fail(loop, attempt, "The host refused the websocket");
        stream->abort();
        return;
    }

    const std::shared_ptr<x::net::WebSocket> socket = x::net::WebSocket::attach(stream, false, attempt->options.limits);
    const std::function<void(std::shared_ptr<x::net::WebSocket>)> onOpen = std::move(attempt->onOpen);

    attempt->done = true;
    loop.cancel(attempt->timer);
    attempt->onOpen = nullptr;
    attempt->onError = nullptr;
    if (onOpen) onOpen(socket);
    socket->start(std::string_view(attempt->buffer).substr(end + 4));
}

// The certificate is checked before a single byte of the application leaves
static void open(x::net::Loop& loop, const std::shared_ptr<Attempt>& attempt, const std::shared_ptr<x::net::Stream>& stream)
{
    const x::net::ConnectOptions& options = attempt->options;

    if (!options.pin.empty() && (!stream->tls() || !x::security::constant_equal(stream->tls()->peerFingerprint(), options.pin))) {
        fail(loop, attempt, "The certificate of the host changed: connection refused");
        stream->abort();
        return;
    }
    attempt->key = x::security::to_base64(x::security::random_bytes(16));
    stream->send("GET " + options.path + " HTTP/1.1\r\nHost: " + host_header(options)
        + "\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: " + attempt->key
        + "\r\nSec-WebSocket-Version: 13\r\nUser-Agent: " + options.userAgent + "\r\n\r\n");
}

void x::net::connect_websocket(x::net::Loop& loop, const x::net::ConnectOptions& options, const x::security::Context& context,
    std::function<void(std::shared_ptr<x::net::WebSocket>)> onOpen, std::function<void(const std::string&)> onError)
{
    const std::shared_ptr<Attempt> attempt = std::make_shared<Attempt>(Attempt{options, std::move(onOpen), std::move(onError), "", "", 0, false});
    const std::function<void(std::string)> refuse = [&loop, attempt](std::string reason) {
        loop.post([&loop, attempt, reason = std::move(reason)] {fail(loop, attempt, reason);});
    };

    // Nothing that would inject a header
    if (options.path.find_first_of("\r\n ") != std::string::npos || options.userAgent.find_first_of("\r\n") != std::string::npos
        || options.host.find_first_of("\r\n /") != std::string::npos) {
        refuse("Invalid connection settings");
        return;
    }
    try {
        x::net::Socket socket = x::net::Socket::connect(options.host, options.port, options.timeout);
        std::optional<x::security::Session> tls;

        if (!options.plain) {
            // No SNI for an address (RFC 6066)
            tls.emplace(context, x::net::IpAddress::parse(options.host) ? std::string() : options.host);
        } else {
            const std::optional<x::net::IpAddress> address = x::net::IpAddress::parse(options.host);

            if (options.host != "localhost" && !(address && address->isLoopback())) {
                refuse("A websocket without TLS stays on this computer");
                return;
            }
        }

        const x::net::Peer peer{x::net::IpAddress::parse(options.host).value_or(x::net::IpAddress{}), options.port};
        const std::shared_ptr<x::net::Stream> stream = std::make_shared<x::net::Stream>(loop, std::move(socket), std::move(tls), peer);

        loop.post([&loop, attempt, stream] {
            const std::weak_ptr<x::net::Stream> weak = stream;

            stream->onOpen([&loop, attempt, weak] {
                if (const std::shared_ptr<x::net::Stream> alive = weak.lock()) open(loop, attempt, alive);
            });
            stream->onData([&loop, attempt, weak](std::string_view data) {
                if (const std::shared_ptr<x::net::Stream> alive = weak.lock()) receive(loop, attempt, alive, data);
            });
            stream->onClose([&loop, attempt](const std::string& error) {fail(loop, attempt, error.empty() ? "Connection closed by the host" : error);});
            attempt->timer = loop.after(attempt->options.timeout, [&loop, attempt, weak] {
                fail(loop, attempt, "The host did not answer in time");
                if (const std::shared_ptr<x::net::Stream> alive = weak.lock()) alive->abort();
            });
            stream->start();
        });
    } catch (const utils::exception::IException& error) {
        refuse(error.what());
    }
}
