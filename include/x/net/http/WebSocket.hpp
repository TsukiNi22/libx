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
##  @file WebSocket.hpp

File Description:
##  WebSocket of a server or of a client, over a stream of a loop
\**************************************************************/

#ifndef X_NET_WEBSOCKET_H
    #define X_NET_WEBSOCKET_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _hot, _nodiscard
    #include "../loop/Stream.hpp"           // x::net::Stream, Loop
    #include "frame.hpp"                    // x::net::FrameReader, FrameLimits, Opcode
    #include <x/security/crypto/bytes.hpp>  // x::security::Bytes
    #include <x/security/tls/Context.hpp>   // x::security::Context, Bytes
    #include <string_view>                  // std::string_view
    #include <functional>                   // std::function
    #include <cstdint>                      // std::uint16_t
    #include <chrono>                       // std::chrono::milliseconds
    #include <memory>                       // std::shared_ptr
    #include <atomic>                       // std::atomic
    #include <string>                       // std::string

namespace x::net { // namespace start

class Server;

//----------------------------------------------------------------//
/* CLASS */

/*
 * Kept alive by its loop until closed. send*() and close() may come from any thread,
 * the callbacks run on the loop
*/
class WebSocket: public std::enable_shared_from_this<x::net::WebSocket> {
    private:
        std::shared_ptr<x::net::Stream> _stream;
        x::net::FrameReader _reader;
        bool _server = true; // frames received are masked, sent unmasked
        std::atomic<bool> _open = true; // false once a close frame left or the stream is gone
        std::function<void(std::string_view)> _onText;
        std::function<void(std::string_view)> _onBinary;
        std::function<void(void)> _onClose; // once, whatever the reason
        x::net::FrameLimits _admitted; // limits after admit()
        std::function<void(void)> _leave; // set while waiting for admit(): frees the place taken
        std::chrono::milliseconds _every{0}; // of keepAlive(), 0: off
        std::uint64_t _beat = 0; // the heartbeat running: an older one stops at its next turn
        std::size_t _left = 0; // bytes waiting at the last ping
        bool _heard = true; // something came since the last ping

        // ---------- Pre-Function -------- //
        void receive_(std::string_view data);
        void arm_(void);
        void beat_(const std::uint64_t beat);
        void frame_(const x::net::Opcode opcode, std::string_view payload);
        void closed_(void);
        void hold_(const x::net::FrameLimits& until, std::function<void(void)> leave); // of the server, before start()

        friend class x::net::Server;

    public:
        // ---------- Pre-Function -------- //
        // The handshake is done: takes the stream, `pending` are bytes already received after it
        _nodiscard static std::shared_ptr<x::net::WebSocket> attach(std::shared_ptr<x::net::Stream> stream, const bool server, const x::net::FrameLimits& limits);
        void sendText(std::string_view text);
        _hot void sendBinary(std::string_view data);
        void close(const int code = 1000, std::string_view reason = "");
        void abort(void); // dropped without close frame
        void admit(void); // logged in: ServerOptions::login no longer applies (nothing without it)
        /*
         * A ping every `every`; the connection is dropped (onClose) when between two of them nothing came from the
         * peer and nothing waiting left: a cut network is seen instead of staying open. 0: off (the default).
         * Longer than the time the peer takes to answer behind the bytes already waiting
        */
        void keepAlive(const std::chrono::milliseconds every);

        // ------------ Function ---------- //
        /* callbacks */
        inline void onText(std::function<void(std::string_view)> callback)   {this->_onText = std::move(callback);};
        inline void onBinary(std::function<void(std::string_view)> callback) {this->_onBinary = std::move(callback);};
        inline void onClose(std::function<void(void)> callback)              {this->_onClose = std::move(callback);};

        /* getter */
        _nodiscard inline bool isOpen(void) const {return this->_open.load();};
        _nodiscard inline std::size_t pendingBytes(void) const     {return this->_stream->pending();};
        _nodiscard inline const x::net::Stream& stream(void) const {return *this->_stream;};
        void start(std::string_view pending)      {if (!pending.empty()) this->receive_(pending);}; // on the loop, once the callbacks are set

        // ---------- Constructor --------- //
        WebSocket(std::shared_ptr<x::net::Stream> stream, const bool server, const x::net::FrameLimits& limits);
};

//----------------------------------------------------------------//
/* STRUCT */
struct ConnectOptions {
    std::string host;
    std::uint16_t port = 0;
    std::string path = "/ws";
    std::string userAgent = "libx";
    x::security::Bytes pin; // expected fingerprint of the certificate, empty: any (check it in onOpen) (only!)
    bool plain = false; // without TLS, loopback only
    std::chrono::milliseconds timeout{10000};
    x::net::FrameLimits limits;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// TLS with `context` (a client one). One of the two callbacks runs once, on the loop. The connection of the
// socket itself blocks the caller, `timeout` at most. Set the callbacks of the socket in onOpen
void connect_websocket(x::net::Loop& loop, const x::net::ConnectOptions& options, const x::security::Context& context,
    std::function<void(std::shared_ptr<x::net::WebSocket>)> onOpen, std::function<void(const std::string&)> onError);

} // namespace end

#endif /* X_NET_WEBSOCKET_H */
