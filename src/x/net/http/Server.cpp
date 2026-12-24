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
##  @file Server.cpp

File Description:
##  HTTP(S) server with routes, uploads, events streams and websocket upgrades
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/loop/Stream.hpp"
#include "x/net/http/Server.hpp"
#include "x/net/http/events.hpp"
#include "x/net/http/parser.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <fstream>
#include <cctype>
#include <atomic>
#include <vector>
#include <mutex>
#include <map>

//----------------------------------------------------------------//
/* DEFINE */
#define X_FILE_PIECE std::size_t{65536} // bytes of a file body read at once
#define X_REFUSED_LINGER std::chrono::seconds(2) // for a client still sending a refused body to read why

struct x::net::Server::Impl: std::enable_shared_from_this<x::net::Server::Impl> {
    struct Route {
        std::string method;
        std::string path;
        x::net::Handler handler = {};
        x::net::AsyncHandler later = {}; // set instead of `handler`
        x::net::UploadHandler upload = {}; // or this one
        std::uint64_t limit = 0; // of the body of an upload
        x::net::EventHandler events = {}; // or this one
        std::function<bool(const x::net::Request&)> allow = {}; // of the events
    };

    struct Websocket {
        std::string path;
        x::net::Upgrade upgrade;
        std::function<bool(const x::net::Request&)> allow;
    };

    // A body taken in pieces
    struct Incoming {
        x::net::Upload upload;
        x::net::detail::ChunkedDecoder chunks;
        std::uint64_t left = 0; // of a body with a length
        std::uint64_t taken = 0;
        std::uint64_t limit = 0;
        bool chunked = false;
        bool head = false;
        bool close = false;
    };

    // One HTTP connection
    struct Connection {
        std::weak_ptr<x::net::Stream> stream;
        std::string buffer;
        std::size_t timer = 0;
        std::size_t turn = 0; // of the answer waited for
        bool closing = false;
        bool waiting = false; // an answer is being made or sent: the next requests wait
        std::shared_ptr<Incoming> upload; // set while its body arrives
        std::shared_ptr<x::net::EventStream::State> events; // set once it is an events stream
    };

    // Shared by every copy of one Reply: a 500 when the last one is dropped without an answer
    struct Pending {
        std::shared_ptr<x::net::detail::Gate> gate; // what a Reply reaches the loop through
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

    // The websockets not admitted yet: they may outlive the server, so does their count
    struct Places {
        std::size_t total = 0;
        std::map<std::string, std::size_t> peers;
    };

    x::net::Loop& loop;
    x::net::ServerOptions options;
    std::shared_ptr<x::security::Context> tls;
    x::net::Socket listener;
    std::vector<Route> routes;
    std::vector<Websocket> websockets;
    x::net::Handler fallback;
    std::function<bool(const x::net::IpAddress&)> filter;
    std::map<std::shared_ptr<x::net::Stream>, std::shared_ptr<Connection>> streams;
    std::atomic<std::uint16_t> port = 0;
    std::atomic<std::size_t> count = 0;
    std::shared_ptr<x::net::detail::Gate> gate = std::make_shared<x::net::detail::Gate>();
    std::shared_ptr<Places> places = std::make_shared<Places>();
    bool uploading = false; // a route takes uploads: the head of a request is looked at first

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

    // The connection waits for one answer, the next requests with it
    _nodiscard std::shared_ptr<Pending> pend(const std::shared_ptr<Connection>& connection, const bool head, const bool close)
    {
        const std::shared_ptr<Pending> pending = std::make_shared<Pending>();

        pending->gate = this->gate;
        pending->server = this->weak_from_this();
        pending->connection = connection;
        pending->turn = ++connection->turn;
        pending->head = head;
        pending->close = close;
        connection->waiting = true;
        this->arm(connection, this->options.replyTimeout);
        return pending;
    };

    void defer(const std::shared_ptr<Connection>& connection, const Route& route, const x::net::Request& request, const bool close)
    {
        const std::shared_ptr<Pending> pending = this->pend(connection, request.method == "HEAD", close);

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
            if (route.method == request.method || (route.method == "GET" && request.method == "HEAD" && !route.upload)) return &route;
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

    _nodiscard const Websocket* websocket_of(std::string_view path) const
    {
        const auto it = std::find_if(this->websockets.begin(), this->websockets.end(), [&](const Websocket& entry) {return matches(entry.path, path);});

        return it == this->websockets.end() ? nullptr : &*it;
    };

    _nodiscard bool full(const std::string& peer) const
    {
        const auto it = this->places->peers.find(peer);
        const std::size_t own = it == this->places->peers.end() ? 0 : it->second;

        return this->places->total >= this->options.login->total || own >= this->options.login->perPeer;
    };

    // A place taken until admit() or the close, the deadline closing who keeps it
    void hold(const std::shared_ptr<x::net::WebSocket>& socket, const std::string& peer)
    {
        const x::net::LoginLimits& login = *this->options.login;
        const std::weak_ptr<x::net::WebSocket> weak = socket;
        x::net::Loop& own = this->loop;
        const std::size_t timer = own.after(login.deadline, [weak] {
            if (const std::shared_ptr<x::net::WebSocket> late = weak.lock()) late->close(1008, "Login timeout");
        });

        ++this->places->total;
        ++this->places->peers[peer];
        socket->hold_({login.message, login.message}, [places = this->places, &own, timer, peer] {
            own.cancel(timer);
            --places->total;
            if (--places->peers[peer] == 0) places->peers.erase(peer);
        });
    };

    // true: the connection is a websocket now (or refused)
    bool upgrade(const std::shared_ptr<x::net::Stream>& stream, const std::shared_ptr<Connection>& connection, const x::net::Request& request)
    {
        const Websocket* entry = this->websocket_of(request.path);

        if (entry == nullptr) return false;

        const std::string_view key = request.header("sec-websocket-key");

        if (request.method != "GET" || key.empty() || !contains_token(request.header("upgrade"), "websocket") || request.header("sec-websocket-version") != "13") {
            this->answer(stream, connection, x::net::Response::text(400, "Websocket upgrade expected\n"), false, true);
            return true;
        }
        if (entry->allow && !entry->allow(request)) {
            this->answer(stream, connection, x::net::Response::error(403), false, true);
            return true;
        }

        const std::string peer = request.peer.text();

        if (this->options.login && this->full(peer)) {
            this->answer(stream, connection, x::net::Response::error(503), false, true);
            return true;
        }

        const x::net::Upgrade handler = entry->upgrade;
        const std::string pending = std::move(connection->buffer);

        stream->send("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " + x::net::websocket_accept(key) + "\r\n\r\n");
        this->loop.cancel(connection->timer);
        this->streams.erase(stream);
        this->count = this->streams.size();
        connection->closing = true;

        const std::shared_ptr<x::net::WebSocket> socket = x::net::WebSocket::attach(stream, true, this->options.frames);

        if (this->options.login) this->hold(socket, peer);
        handler(socket, request);
        socket->start(pending);
        return true;
    };

    // Behind a relay of this computer (cloudflared), the real address comes in a header. false: filtered, dropped
    _nodiscard bool admitted(const std::shared_ptr<x::net::Stream>& stream, x::net::Request& request) const
    {
        if (!request.peer.isLoopback()) return true;

        const std::optional<x::net::IpAddress> real = x::net::IpAddress::parse(request.header("cf-connecting-ip"));

        if (!real) return true;
        request.peer = *real;
        if (!this->filter || this->filter(request.peer)) return true;
        stream->abort();
        return false;
    };

    static void abort_upload(const x::net::Upload& upload)
    {
        try {
            if (upload.aborted) upload.aborted();
        } catch (const std::exception&) {
            return; // utils::exception::IException included
        }
    };

    // The connection is gone: what was going on in it is told
    static void lost(const std::shared_ptr<Connection>& connection)
    {
        const std::shared_ptr<Incoming> incoming = std::move(connection->upload);
        const std::shared_ptr<x::net::EventStream::State> events = std::move(connection->events);

        connection->closing = true;
        if (incoming) abort_upload(incoming->upload);
        if (events) events->end();
    };

    // The answer, what follows read and dropped for a moment: closing at once could lose the answer on the way
    void refuse(const std::shared_ptr<x::net::Stream>& stream, const std::shared_ptr<Connection>& connection,
        const x::net::Response& response, const bool head)
    {
        if (!response.file.empty()) return this->answer(stream, connection, response, head, true);
        connection->closing = true;
        connection->buffer.clear();
        stream->send(x::net::serialize(response, this->options.headers, head, true));
        this->arm(connection, X_REFUSED_LINGER);
    };

    // true: the request is an upload, its head taken from the buffer (refused or started)
    _nodiscard bool start_upload(const std::shared_ptr<x::net::Stream>& stream, const std::shared_ptr<Connection>& connection, x::net::Request& request)
    {
        std::size_t size = 0;
        bool old = false;
        bool known = false;

        // Anything wrong with the head is answered by parse_request
        if (x::net::detail::parse_head(connection->buffer, request, this->options.limits, size, old) != x::net::Parse::Complete) return false;

        const Route* route = this->find(request, known);

        if (route == nullptr || !route->upload || this->websocket_of(request.path) != nullptr) return false;
        connection->buffer.erase(0, size);
        if (!this->admitted(stream, request)) return true;

        const bool head = request.method == "HEAD";
        const bool chunked = request.headers.contains("transfer-encoding");
        const bool sized = request.headers.contains("content-length");
        std::uint64_t length = 0;
        int status = 0;

        if (chunked && (sized || old)) {
            status = 400; // two ways of telling where it ends
        } else if (chunked && x::app::lower(request.header("transfer-encoding")) != "chunked") {
            status = 501;
        } else if (sized) {
            const x::net::Parse announced = x::net::detail::parse_length(request.header("content-length"), length);

            if (announced == x::net::Parse::Invalid) status = 400;
            else if (announced == x::net::Parse::BodyLimit || length > route->limit) status = 413;
        }
        if (status != 0) {
            this->refuse(stream, connection, x::net::Response::error(status), head);
            return true;
        }

        std::variant<x::net::Upload, x::net::Response> choice;

        try {
            choice = route->upload(request);
        } catch (const std::exception&) {
            choice = x::net::Response::error(500); // utils::exception::IException included
        }
        if (const x::net::Response* refusal = std::get_if<x::net::Response>(&choice)) {
            this->refuse(stream, connection, *refusal, head);
            return true;
        }
        if (connection->closing) { // dropped by the handler
            abort_upload(std::get<x::net::Upload>(choice));
            return true;
        }

        const std::shared_ptr<Incoming> incoming = std::make_shared<Incoming>();

        incoming->upload = std::move(std::get<x::net::Upload>(choice));
        incoming->left = length;
        incoming->limit = route->limit;
        incoming->chunked = chunked;
        incoming->head = head;
        incoming->close = contains_token(request.header("connection"), "close");
        connection->upload = incoming;
        if (!old && (chunked || length > 0) && x::app::lower(request.header("expect")) == "100-continue") stream->send("HTTP/1.1 100 Continue\r\n\r\n");
        return true;
    };

    // The part of the body received. true: the whole body, false: nothing more until other bytes arrive
    _nodiscard bool take(const std::shared_ptr<x::net::Stream>& stream, const std::shared_ptr<Connection>& connection)
    {
        const std::shared_ptr<Incoming> incoming = connection->upload; // a callback may end the connection
        x::net::detail::Chunk result = x::net::detail::Chunk::More;
        int status = 0;
        const std::function<bool(std::string_view)> sink = [&](std::string_view piece) {
            if (piece.size() > incoming->limit - incoming->taken) {
                status = 413;
                return false;
            }
            incoming->taken += piece.size();
            try {
                if (incoming->upload.data && !incoming->upload.data(piece)) status = 400;
            } catch (const std::exception&) {
                status = 500; // utils::exception::IException included
            }
            return status == 0 && connection->upload == incoming;
        };

        this->arm(connection, this->options.requestTimeout); // for each piece, not for the whole body
        if (incoming->chunked) {
            result = incoming->chunks.feed(connection->buffer, sink);
        } else {
            const std::size_t size = static_cast<std::size_t>(std::min<std::uint64_t>(incoming->left, connection->buffer.size()));

            if (size > 0 && sink(std::string_view(connection->buffer).substr(0, size))) incoming->left -= size;
            connection->buffer.erase(0, std::min(size, connection->buffer.size()));
            if (incoming->left == 0) result = x::net::detail::Chunk::Done;
        }
        if (connection->upload != incoming) return false; // ended from inside the callback
        if (result == x::net::detail::Chunk::Invalid) status = 400;
        if (status == 0 && result != x::net::detail::Chunk::Done) return false;
        connection->upload.reset();
        if (status != 0) {
            // A body refused by `data` or by its failure is known to the application already
            if (status == 413 || result == x::net::detail::Chunk::Invalid) abort_upload(incoming->upload);
            this->refuse(stream, connection, x::net::Response::error(status), incoming->head);
            return false;
        }
        this->complete(connection, *incoming);
        return true;
    };

    void complete(const std::shared_ptr<Connection>& connection, const Incoming& incoming)
    {
        const std::shared_ptr<Pending> pending = this->pend(connection, incoming.head, incoming.close);

        try {
            if (incoming.upload.done) incoming.upload.done([pending](x::net::Response response) {pending->send(std::move(response));});
        } catch (const std::exception&) {
            pending->send(x::net::Response::error(500)); // utils::exception::IException included
        }
    };

    void open_events(const std::shared_ptr<x::net::Stream>& stream, const std::shared_ptr<Connection>& connection,
        const Route& route, const x::net::Request& request)
    {
        const bool head = request.method == "HEAD";
        x::net::Response response;

        try {
            if (route.allow && !route.allow(request)) response = x::net::Response::error(403);
        } catch (const std::exception&) {
            response = x::net::Response::error(500); // utils::exception::IException included
        }
        if (response.status != 200) return this->answer(stream, connection, response, head, true);
        response.type = "text/event-stream";
        response.headers = {{"X-Accel-Buffering", "no"}}; // a relay must not keep the events back

        const std::string_view empty = "Content-Length: 0\r\n";
        std::string headers = x::net::serialize(response, this->options.headers, true, true);
        const std::size_t length = headers.find(empty); // the body ends when the connection does

        if (length != std::string::npos) headers.erase(length, empty.size());
        this->loop.cancel(connection->timer);
        connection->closing = true; // nothing more is read from it
        connection->buffer.clear();
        if (head) {
            stream->send(std::move(headers));
            stream->close();
            return;
        }

        const std::shared_ptr<x::net::EventStream::State> state = std::make_shared<x::net::EventStream::State>();

        state->gate = this->gate;
        state->stream = stream;
        state->backlog = this->options.eventBacklog;
        connection->events = state;
        stream->send(std::move(headers));
        try {
            route.events(std::make_shared<x::net::EventStream>(state), request);
        } catch (const std::exception&) {
            stream->close(); // utils::exception::IException included
        }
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
            if (connection->upload) {
                if (!this->take(stream, connection)) return;
                continue;
            }

            x::net::Request request;

            request.peer = stream->peer().address;
            if (this->uploading && this->start_upload(stream, connection, request)) continue;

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
            if (!this->admitted(stream, request)) return;
            if (this->upgrade(stream, connection, request)) return;

            const bool close = contains_token(request.header("connection"), "close");
            bool known = false;
            const Route* route = this->find(request, known);

            if (route != nullptr && route->events) {
                this->open_events(stream, connection, *route, request);
                return;
            }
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
                lost(connection);
            });
            this->streams.emplace(stream, connection);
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

        const std::map<std::shared_ptr<x::net::Stream>, std::shared_ptr<Connection>> open = this->streams;

        // Told here too: a loop that is not running would never do it
        for (const auto &[stream, connection]: open) {
            lost(connection);
            stream->abort();
        }
        this->streams.clear();
        this->count = 0;
    };
};

void x::net::Server::route(std::string method, std::string path, x::net::Handler handler)
{
    this->_impl->routes.push_back({.method = std::move(method), .path = std::move(path), .handler = std::move(handler)});
}

void x::net::Server::routeAsync(std::string method, std::string path, x::net::AsyncHandler handler)
{
    this->_impl->routes.push_back({.method = std::move(method), .path = std::move(path), .later = std::move(handler)});
}

void x::net::Server::routeUpload(std::string method, std::string path, x::net::UploadHandler handler, const std::uint64_t limit)
{
    this->_impl->routes.push_back({.method = std::move(method), .path = std::move(path), .upload = std::move(handler), .limit = limit});
    this->_impl->uploading = true;
}

void x::net::Server::events(std::string path, x::net::EventHandler handler, std::function<bool(const x::net::Request&)> allow)
{
    this->_impl->routes.push_back({.method = "GET", .path = std::move(path), .events = std::move(handler), .allow = std::move(allow)});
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
