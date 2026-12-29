/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file Session.hpp

File Description:
##  Connections of an application between paired devices: who it is, what it may do
\**************************************************************/

#ifndef X_XID_SESSION_H
    #define X_XID_SESSION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _cold, _nodiscard
    #include "Store.hpp"                        // x::xid::Store
    #include "lists.hpp"                        // x::xid::Scopes
    #include <x/net/socket/TlsStream.hpp>       // x::net::TlsStream, TlsListener
    #include <x/app/settings/access.hpp>        // x::app::Value
    #include <string_view>                      // std::string_view
    #include <functional>                       // std::function
    #include <optional>                         // std::optional
    #include <cstdint>                          // std::uint16_t
    #include <memory>                           // std::shared_ptr
    #include <chrono>                           // std::chrono::milliseconds
    #include <string>                           // std::string

namespace x::xid { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class LinkError {
    None,
    Unreachable,
    NotPaired, // no computer of this id accepted here with xid:host
    Refused,   // by the computer: this device is not accepted there
    Other,     // another device or application answers there
    Rollback,  // see StoreState: this device has to be paired again
    Protocol,
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * An authenticated connection of one application, the lists already swapped: TLS 1.3 with a certificate on both
 * sides, no resumption nor early data, X25519MLKEM768 first
 * The right to use is asked for every action, never kept: a device revoked loses its connection at its next request
 * One thread at a time
*/
class Connection {
    private:
        x::xid::Store& _store;
        x::net::TlsStream _stream;
        std::string _app;
        std::string _device;
        std::string _buffer{}; // received, not a whole message yet
        bool _closed = false;

    public:
        // ---------- Pre-Function -------- //
        // A right is given without the name of the application: "write" asks the scope "<app>:write"
        _nodiscard bool allows(std::string_view right) const; // now
        _nodiscard x::xid::Scopes rights(void) const; // of this application, now
        _nodiscard std::string name(void) const; // of the other device

        /* messages: length of 4 bytes (big endian) then a JSON object of X_XID_FRAME_MAX bytes at most, else false */
        _nodiscard bool send(const x::app::Value& message, const std::chrono::milliseconds timeout);
        _nodiscard std::optional<x::app::Value> receive(const std::chrono::milliseconds timeout); // nullopt: nothing, or closed()
        // Both directions from one thread (TlsStream::queue): never waits, goes out during receive() and pump().
        // false: closed, message too long, or `limit` bytes or more already wait
        _nodiscard bool queue(const x::app::Value& message, const std::size_t limit);
        _nodiscard x::net::Io pump(void); // Done: nothing waits, Later, Gone: closed
        // Client side: false when the computer says this device does not have this right
        _nodiscard bool ask(std::string_view right, const std::chrono::milliseconds timeout);
        // Computer side: waits for one request, does it when the right is there, answers. false: the connection ended
        _nodiscard bool serve(const std::function<void(std::string_view right)>& handle, const std::chrono::milliseconds timeout);

        // What came with the greeting and after, for a protocol of its own: taken before stream() is read
        _nodiscard std::string take_buffered(void);

        void close(void);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline bool closed(void) const               {return this->_closed;};
        _nodiscard inline const std::string& device(void) const {return this->_device;}; // id of the other side
        _nodiscard inline x::net::TlsStream& stream(void)       {return this->_stream;}; // for a protocol of its own

        // ---------- Constructor --------- //
        // Server and connect() make it, `buffered`: what they already read of the stream
        Connection(x::xid::Store& store, x::net::TlsStream stream, std::string app, std::string device, std::string buffered = {});
};

// The computer side of one application
class Server {
    private:
        x::xid::Store& _store;
        std::string _app;
        x::net::TlsListener _listener;
        std::string _certificate{}; // the one served
        struct Waiting;
        std::shared_ptr<Waiting> _waiting{}; // who came and is not in yet

    public:
        // ---------- Pre-Function -------- //
        // nullopt: nobody, or one which is not let in: no certificate of this application, no right of it nor
        // xid:trust, or revoked
        // A slow client does not hold the others: the call may last a few seconds more than `timeout` while one
        // which came is still greeting
        _nodiscard std::optional<x::xid::Connection> accept(const std::chrono::milliseconds timeout);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::uint16_t port(void) const {return this->_listener.port();}; // the one bound, when 0 was asked
        _nodiscard inline int fd(void) const             {return this->_listener.fd();};

        // ---------- Constructor --------- //
        // throws InvalidArgument (app), SocketInit, Encryption
        _cold Server(x::xid::Store& store, std::string app, const std::string& address, const std::uint16_t port);
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The device side: to the computer of this id, which must show a certificate of the same application
_cold _nodiscard std::optional<x::xid::Connection> connect(x::xid::Store& store, std::string_view app, std::string_view computer,
    const std::string& host, const std::uint16_t port, const std::chrono::milliseconds timeout, x::xid::LinkError& error);
_nodiscard std::string_view link_error_text(const x::xid::LinkError error);

} // namespace end

#endif /* X_XID_SESSION_H */
