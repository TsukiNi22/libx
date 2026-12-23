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
##  @file Server.cpp

File Description:
##  HTTP(S) server with routes and websocket upgrades
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/loop/Stream.hpp"
#include "x/net/http/Server.hpp"
#include <algorithm>
#include <cctype>
#include <atomic>
#include <vector>
#include <set>

struct x::net::Server::Impl: std::enable_shared_from_this<x::net::Server::Impl> {
    struct Route {
        std::string method;
        std::string path;
        x::net::Handler handler;
    };

    struct Websocket {
        std::string path;
        x::net::Upgrade upgrade;
        std::function<bool(const x::net::Request&)> allow;
    };

    // One HTTP connection
    struct Connection {
        std::weak_ptr<x::net::Stream> stream;
        std::string buffer;
        std::size_t timer = 0;
        bool closing = false;
    };

    x::net::Loop& loop;
    x::net::ServerOptions options;
    std::shared_ptr<x::security::Context> tls;
    x::net::Socket listener;
    std::vector<Route> routes;
    std::vector<Websocket> websockets;
    x::net::Handler fallback;
    std::function<bool(const x::net::IpAddress&)> filter;
    std::set<std::shared_ptr<x::net::Stream>> streams;
    std::atomic<std::uint16_t> port = 0;
    std::atomic<std::size_t> count = 0;

    explicit Impl(x::net::Loop& owner): loop{owner} { /* Nothing */ };

    _nodiscard static bool matches(std::string_view pattern, std::string_view path)
    {
        if (pattern.ends_with('*')) return path.starts_with(pattern.substr(0, pattern.size() - 1));
        return pattern == path;
    };

    _nodiscard static bool contains_token(std::string_view value, std::string_view token)
    {
        std::string lower(value);

        std::transform(lower.begin(), lower.end(), lower.begin(), [](const unsigned char c) {return static_cast<char>(std::tolower(c));});
        return lower.find(token) != std::string::npos;
    };

    void arm(const std::shared_ptr<Connection>& connection)
    {
        const std::weak_ptr<x::net::Stream> weak = connection->stream;

        this->loop.cancel(connection->timer);
        connection->timer = this->loop.after(this->options.requestTimeout, [weak] {
            if (const std::shared_ptr<x::net::Stream> stream = weak.lock()) stream->abort();
        });
    };

    void answer(const std::shared_ptr<x::net::Stream>& stream, Connection& connection, const x::net::Response& response, const bool head, const bool close)
    {
        stream->send(x::net::serialize(response, this->options.headers, head, close));
        if (!close) return;
        connection.closing = true;
        connection.buffer.clear();
        stream->close();
    };

    _nodiscard x::net::Response respond(const x::net::Request& request) const
    {
        const bool reading = request.method == "GET" || request.method == "HEAD";
        bool known = false; // the path exists under another method

        try {
            for (const Route& route: this->routes) {
                if (!matches(route.path, request.path)) continue;
                if (route.method == request.method || (route.method == "GET" && request.method == "HEAD")) return route.handler(request);
                known = true;
            }
            if (known) return x::net::Response::error(405);
            if (this->fallback) return reading ? this->fallback(request) : x::net::Response::error(405);
            return x::net::Response::error(404);
        } catch (const std::exception&) {
            return x::net::Response::error(500); // utils::exception::IException included
        }
    };

    // true: the connection is a websocket now (or refused)
    bool upgrade(const std::shared_ptr<x::net::Stream>& stream, const std::shared_ptr<Connection>& connection, const x::net::Request& request)
    {
        const auto it = std::find_if(this->websockets.begin(), this->websockets.end(), [&](const Websocket& entry) {return matches(entry.path, request.path);});

        if (it == this->websockets.end()) return false;

        const std::string_view key = request.header("sec-websocket-key");

        if (request.method != "GET" || key.empty() || !contains_token(request.header("upgrade"), "websocket") || request.header("sec-websocket-version") != "13") {
            this->answer(stream, *connection, x::net::Response::text(400, "Websocket upgrade expected\n"), false, true);
            return true;
        }
        if (it->allow && !it->allow(request)) {
            this->answer(stream, *connection, x::net::Response::error(403), false, true);
            return true;
        }

        const x::net::Upgrade handler = it->upgrade;
        const std::string pending = std::move(connection->buffer);

        stream->send("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " + x::net::websocket_accept(key) + "\r\n\r\n");
        this->loop.cancel(connection->timer);
        this->streams.erase(stream);
        this->count = this->streams.size();
        connection->closing = true;

        const std::shared_ptr<x::net::WebSocket> socket = x::net::WebSocket::attach(stream, true, this->options.frames);

        handler(socket, request);
        socket->start(pending);
        return true;
    };

    void receive(const std::shared_ptr<x::net::Stream>& stream, const std::shared_ptr<Connection>& connection, std::string_view data)
    {
        if (connection->closing) return;
        connection->buffer.append(data);
        while (!connection->closing) {
            x::net::Request request;

            request.peer = stream->peer().address;

            const x::net::Parse result = x::net::parse_request(connection->buffer, request, this->options.limits);
            int status = 0;

            switch (result) {
                case x::net::Parse::Incomplete: return;
                case x::net::Parse::Complete: break;
                case x::net::Parse::Invalid: status = 400; break;
                case x::net::Parse::HeaderLimit: status = 431; break;
                case x::net::Parse::BodyLimit: status = 413; break;
                case x::net::Parse::Unsupported: status = 501; break;
            }
            if (status != 0) {
                this->answer(stream, *connection, x::net::Response::error(status), false, true);
                return;
            }

            // Behind a relay of this computer (cloudflared), the real address comes in a header
            if (request.peer.isLoopback()) {
                if (const std::optional<x::net::IpAddress> real = x::net::IpAddress::parse(request.header("cf-connecting-ip"))) {
                    request.peer = *real;
                    if (this->filter && !this->filter(request.peer)) {
                        stream->abort();
                        return;
                    }
                }
            }
            if (this->upgrade(stream, connection, request)) return;

            const bool close = contains_token(request.header("connection"), "close");

            this->arm(connection);
            this->answer(stream, *connection, this->respond(request), request.method == "HEAD", close);
        }
    };

    void accept(void)
    {
        x::net::Peer peer;

        // Bounded per turn: the open connections are served too
        for (int i = 0; i < 64; ++i) {
            std::optional<x::net::Socket> socket = this->listener.accept(peer);

            if (!socket) return;
            if (this->streams.size() >= this->options.maxConnections) continue;
            if (this->filter && !this->filter(peer.address)) continue;

            std::optional<x::security::Session> session;

            if (this->tls) session.emplace(*this->tls);

            const std::shared_ptr<x::net::Stream> stream = std::make_shared<x::net::Stream>(this->loop, std::move(*socket), std::move(session), peer);
            const std::shared_ptr<Connection> connection = std::make_shared<Connection>();
            const std::weak_ptr<Impl> weak = this->weak_from_this();

            connection->stream = stream;
            stream->onData([weak, connection](std::string_view data) {
                const std::shared_ptr<Impl> server = weak.lock();
                const std::shared_ptr<x::net::Stream> alive = connection->stream.lock();

                if (server && alive) server->receive(alive, connection, data);
            });
            stream->onClose([weak, connection](const std::string&) {
                const std::shared_ptr<Impl> server = weak.lock();

                if (!server) return;
                server->loop.cancel(connection->timer);
                server->streams.erase(connection->stream.lock());
                server->count = server->streams.size();
            });
            this->streams.insert(stream);
            this->count = this->streams.size();
            this->arm(connection);
            stream->start();
        }
    };

    void stop(void)
    {
        if (this->listener.valid()) this->loop.unwatch(this->listener.fd());
        this->listener.close();
        this->port = 0;

        const std::set<std::shared_ptr<x::net::Stream>> open = this->streams;

        for (const std::shared_ptr<x::net::Stream>& stream: open) stream->abort();
        this->streams.clear();
        this->count = 0;
    };
};

void x::net::Server::route(std::string method, std::string path, x::net::Handler handler)
{
    this->_impl->routes.push_back({std::move(method), std::move(path), std::move(handler)});
}

void x::net::Server::fallback(x::net::Handler handler) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    this->_impl->fallback = std::move(handler);
}

void x::net::Server::websocket(std::string path, x::net::Upgrade upgrade, std::function<bool(const x::net::Request&)> allow)
{
    this->_impl->websockets.push_back({std::move(path), std::move(upgrade), std::move(allow)});
}

void x::net::Server::filter(std::function<bool(const x::net::IpAddress&)> accept) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    this->_impl->filter = std::move(accept);
}

void x::net::Server::listen(const x::net::ServerOptions& options, std::shared_ptr<x::security::Context> tls)
{
    const std::optional<x::net::IpAddress> address = x::net::IpAddress::parse(options.address);

    if (!tls && !(address && address->isLoopback())) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::SocketInit, "A server without TLS stays on this computer: " + options.address);
    }
    this->stop();

    x::net::Socket listener = x::net::Socket::listen(options.address, options.port);

    this->_impl->loop.invoke([&] {
        Impl* impl = this->_impl.get();

        impl->options = options;
        impl->tls = std::move(tls);
        impl->port = listener.port();
        impl->listener = std::move(listener);
        impl->loop.watch(impl->listener.fd(), [impl](const x::net::Ready&) {impl->accept();});
    });
}

void x::net::Server::stop(void)
{
    this->_impl->loop.invoke([this] {this->_impl->stop();});
}

_nodiscard std::uint16_t x::net::Server::port(void) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return this->_impl->port;
}

_nodiscard std::size_t x::net::Server::connections(void) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return this->_impl->count;
}

x::net::Server::Server(x::net::Loop& loop)
: _impl{std::make_shared<Impl>(loop)}
{
    /* Nothing */
}

x::net::Server::~Server()
{
    try {this->stop();} catch (...) {}
}
