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
##  @file Server.hpp

File Description:
##  HTTP(S) server with routes and websocket upgrades
\**************************************************************/

#ifndef X_NET_SERVER_H
    #define X_NET_SERVER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _cold, _nodiscard
    #include "../loop/Loop.hpp"             // x::net::Loop
    #include "WebSocket.hpp"                // x::net::WebSocket, FrameLimits
    #include "Response.hpp"                 // x::net::Response, SecurityHeaders
    #include "Request.hpp"                  // x::net::Request, RequestLimits
    #include <x/security/tls/Context.hpp>   // x::security::Context
    #include <string_view>                  // std::string_view
    #include <functional>                   // std::function
    #include <cstdint>                      // std::uint16_t
    #include <cstddef>                      // std::size_t
    #include <chrono>                       // std::chrono::milliseconds
    #include <memory>                       // std::shared_ptr
    #include <string>                       // std::string

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Handler = std::function<x::net::Response(const x::net::Request&)>;
using Upgrade = std::function<void(std::shared_ptr<x::net::WebSocket>, const x::net::Request&)>;
// The answer of an asynchronous handler: from any thread, once (later calls are ignored)
using Reply = std::function<void(x::net::Response)>;
// Gets the request and hands its work elsewhere: keep a copy of the request and of the reply, not references
using AsyncHandler = std::function<void(const x::net::Request&, x::net::Reply)>;

//----------------------------------------------------------------//
/* STRUCT */
struct ServerOptions {
    std::string address = "127.0.0.1"; // loopback unless asked otherwise
    std::uint16_t port = 0; // 0 = any free one
    std::size_t maxConnections = 64;
    std::chrono::milliseconds requestTimeout{10000}; // handshake and request
    std::chrono::milliseconds replyTimeout{120000}; // an asynchronous answer, and each piece of a file read
    x::net::RequestLimits limits;
    x::net::SecurityHeaders headers;
    x::net::FrameLimits frames;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Handlers run on the thread of the loop: they answer quickly. Routes, filter and handlers are set before
 * listen(). Every answer has strict security headers
*/
class Server {
    private:
        struct Impl;
        std::shared_ptr<Impl> _impl;

    public:
        // ---------- Pre-Function -------- //
        /* routes: method "GET" also answers HEAD. A path ending with '*' is a prefix */
        void route(std::string method, std::string path, x::net::Handler handler);
        /*
         * Answered later, from any thread: the loop serves the others meanwhile, the next requests of the same
         * connection wait. 500 when every copy of the reply is dropped unanswered, the connection is dropped
         * after replyTimeout; a reply made after that, or after the server is gone, is ignored
        */
        void routeAsync(std::string method, std::string path, x::net::AsyncHandler handler);
        void fallback(x::net::Handler handler); // no route matched (static files)
        void websocket(std::string path, x::net::Upgrade upgrade, std::function<bool(const x::net::Request&)> allow = nullptr); // allow false: 403
        void filter(std::function<bool(const x::net::IpAddress&)> accept); // false: connection dropped (banned address)

        /* life */
        // Without TLS context only a loopback address is accepted. Throws SocketInit
        void listen(const x::net::ServerOptions& options, std::shared_ptr<x::security::Context> tls = nullptr);
        void stop(void); // no more connections, the open websockets stay
        _nodiscard std::uint16_t port(void) const; // 0: not listening
        _nodiscard std::size_t connections(void) const; // http connections open (websockets not counted)

        // ---------- Constructor --------- //
        explicit Server(x::net::Loop& loop);

        // ----------- Destructor --------- //
        ~Server();
};

} // namespace end

#endif /* X_NET_SERVER_H */
