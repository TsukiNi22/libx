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
#include <fstream>
#include <cctype>
#include <atomic>
#include <vector>
#include <mutex>
#include <set>

//----------------------------------------------------------------//
/* DEFINE */
#define X_FILE_PIECE std::size_t{65536} // bytes of a file body read at once

struct x::net::Server::Impl: std::enable_shared_from_this<x::net::Server::Impl> {
    struct Route {
        std::string method;
        std::string path;
        x::net::Handler handler;
        x::net::AsyncHandler later; // set instead of `handler`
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
        std::size_t turn = 0; // of the answer waited for
        bool closing = false;
        bool waiting = false; // an answer is being made or sent: the next requests wait
    };

    // What a Reply reaches the loop through, cut when the server goes away
    struct Gate {
        std::mutex lock;
        x::net::Loop* loop = nullptr;
    };

    // Shared by every copy of one Reply: a 500 when the last one is dropped without an answer
    struct Pending {
        std::shared_ptr<Gate> gate;
        std::weak_ptr<Impl> server;
        std::shared_ptr<Connection> connection;
        std::size_t turn = 0;
        bool head = false;
        bool close = false;
        std::atomic<bool> done = false;

        void send(x::net::Response response)
        {
            if (this->done.exchange(true)) return;

            const std::lock_guard held(this->gate->lock);

            if (this->gate->loop == nullptr) return;
            this->gate->loop->post([server = this->server, connection = this->connection, turn = this->turn,
                head = this->head, close = this->close, response = std::move(response)] {
                if (const std::shared_ptr<Impl> alive = server.lock()) alive->deliver(connection, turn, response, head, close);
            });
        };

        ~Pending()
        {
            try {this->send(x::net::Response::error(500));} catch (...) {}
        };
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
    std::shared_ptr<Gate> gate = std::make_shared<Gate>();

    explicit Impl(x::net::Loop& owner): loop{owner} {this->gate->loop = &owner;};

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

    // The connection is dropped after `delay` without this being called again
    void arm(const std::shared_ptr<Connection>& connection, const std::chrono::milliseconds delay)
    {
        const std::weak_ptr<x::net::Stream> weak = connection->stream;

        this->loop.cancel(connection->timer);
        connection->timer = this->loop.after(delay, [weak] {
            if (const std::shared_ptr<x::net::Stream> stream = weak.lock()) stream->abort();
        });
    };

    void answer(const std::shared_ptr<x::net::Stream>& stream, const std::shared_ptr<Connection>& connection,
        const x::net::Response& response, const bool head, const bool close)
    {
        std::shared_ptr<std::ifstream> file;

        if (!response.file.empty() && !head && response.length > 0) {
            file = std::make_shared<std::ifstream>(response.file, std::ios::binary);
            if (!*file || !file->seekg(static_cast<std::streamoff>(response.offset)))
                return this->answer(stream, connection, x::net::Response::error(404), head, close);
        }
        stream->send(x::net::serialize(response, this->options.headers, head, close));
        if (file) this->stream_file(stream, connection, std::move(file), response.length);
        if (!close) return;
        connection->closing = true;
        connection->buffer.clear();
        stream->close(); // once the file is sent
    };

    void stream_file(const std::shared_ptr<x::net::Stream>& stream, const std::shared_ptr<Connection>& connection,
        std::shared_ptr<std::ifstream> file, const std::uint64_t length)
    {
        const std::weak_ptr<Impl> weak = this->weak_from_this();
        const std::size_t turn = ++connection->turn;
        std::uint64_t left = length;

        connection->waiting = true;
        this->arm(connection, this->options.replyTimeout);
        stream->pull([weak, connection, file = std::move(file), left, turn](std::string& piece) mutable {
            const std::shared_ptr<Impl> server = weak.lock();
            const std::shared_ptr<x::net::Stream> alive = connection->stream.lock();

            piece.resize(static_cast<std::size_t>(std::min<std::uint64_t>(left, X_FILE_PIECE)));
            file->read(piece.data(), static_cast<std::streamsize>(piece.size()));
            piece.resize(static_cast<std::size_t>(file->gcount()));
            left -= piece.size();
            if (!server || !alive) return false;
            // Shorter than announced: the peer must not take what follows for the rest of it
            if (piece.empty() && left > 0) {
                alive->abort();
                return false;
            }
            server->arm(connection, server->options.replyTimeout);
            if (left > 0) return true;
            server->loop.post([weak, connection, turn] {
                if (const std::shared_ptr<Impl> still = weak.lock()) still->resume(connection, turn);
            });
            return false;
        });
    };

    // The answer that held the connection is sent: the requests received meanwhile
    void resume(const std::shared_ptr<Connection>& connection, const std::size_t turn)
    {
        const std::shared_ptr<x::net::Stream> stream = connection->stream.lock();

        if (!stream || connection->closing || !connection->waiting || connection->turn != turn) return;
        connection->waiting = false;
        this->arm(connection, this->options.requestTimeout);
        this->receive(stream, connection, {});
    };

    void deliver(const std::shared_ptr<Connection>& connection, const std::size_t turn, const x::net::Response& response,
        const bool head, const bool close)
    {
        const std::shared_ptr<x::net::Stream> stream = connection->stream.lock();

        if (!stream || connection->closing || !connection->waiting || connection->turn != turn) return;
        connection->waiting = false;
        this->arm(connection, this->options.requestTimeout);
        this->answer(stream, connection, response, head, close);
        this->receive(stream, connection, {});
    };

    void defer(const std::shared_ptr<Connection>& connection, const Route& route, const x::net::Request& request, const bool close)
    {
        const std::shared_ptr<Pending> pending = std::make_shared<Pending>();

        pending->gate = this->gate;
        pending->server = this->weak_from_this();
        pending->connection = connection;
        pending->turn = ++connection->turn;
        pending->head = request.method == "HEAD";
        pending->close = close;
        connection->waiting = true;
        this->arm(connection, this->options.replyTimeout);
        try {
            route.later(request, [pending](x::net::Response response) {pending->send(std::move(response));});
        } catch (const std::exception&) {
            pending->send(x::net::Response::error(500)); // utils::exception::IException included
        }
    };

    // nullptr: no route; known: the path exists under another method
    _nodiscard const Route* find(const x::net::Request& request, bool& known) const
    {
        for (const Route& route: this->routes) {
            if (!matches(route.path, request.path)) continue;
            if (route.method == request.method || (route.method == "GET" && request.method == "HEAD")) return &route;
            known = true;
        }
        return nullptr;
    };

    _nodiscard x::net::Response respond(const x::net::Request& request, const Route* route, const bool known) const
    {
        const bool reading = request.method == "GET" || request.method == "HEAD";

        try {
            if (route != nullptr) return route->handler(request);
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
            this->answer(stream, connection, x::net::Response::text(400, "Websocket upgrade expected\n"), false, true);
            return true;
        }
        if (it->allow && !it->allow(request)) {
            this->answer(stream, connection, x::net::Response::error(403), false, true);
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
        // What is sent ahead while an answer is waited for is bounded too
        if (connection->waiting && connection->buffer.size() > this->options.limits.header + this->options.limits.body) {
            stream->abort();
            return;
        }
        while (!connection->closing && !connection->waiting) {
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
                this->answer(stream, connection, x::net::Response::error(status), false, true);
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
            bool known = false;
            const Route* route = this->find(request, known);

            if (route != nullptr && route->later) {
                this->defer(connection, *route, request, close);
                continue;
            }
            this->arm(connection, this->options.requestTimeout);
            this->answer(stream, connection, this->respond(request, route, known), request.method == "HEAD", close);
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
            this->arm(connection, this->options.requestTimeout);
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
    this->_impl->routes.push_back({std::move(method), std::move(path), std::move(handler), {}});
}

void x::net::Server::routeAsync(std::string method, std::string path, x::net::AsyncHandler handler)
{
    this->_impl->routes.push_back({std::move(method), std::move(path), {}, std::move(handler)});
}

void x::net::Server::fallback(x::net::Handler handler) // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    this->_impl->fallback = std::move(handler);
}

void x::net::Server::websocket(std::string path, x::net::Upgrade upgrade, std::function<bool(const x::net::Request&)> allow)
{
    this->_impl->websockets.push_back({std::move(path), std::move(upgrade), std::move(allow)});
}

void x::net::Server::filter(std::function<bool(const x::net::IpAddress&)> accept) // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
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

_nodiscard std::uint16_t x::net::Server::port(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->port;
}

_nodiscard std::size_t x::net::Server::connections(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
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
    {
        const std::lock_guard held(this->_impl->gate->lock);

        this->_impl->gate->loop = nullptr; // a late Reply has nowhere to go
    }
    try {this->stop();} catch (...) {}
}
