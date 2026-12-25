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
##  @file Socket.hpp

File Description:
##  Non blocking TCP and UDP sockets
\**************************************************************/

#ifndef X_NET_SOCKET_H
    #define X_NET_SOCKET_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _nodiscard
    #include "IpAddress.hpp"    // x::net::IpAddress
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <cstdint>          // std::uint16_t
    #include <chrono>           // std::chrono::milliseconds
    #include <string>           // std::string

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Io {
    Done,  // bytes moved
    Later, // nothing now
    Gone,  // closed or failed
};

//----------------------------------------------------------------//
/* STRUCT */
struct Peer {
    x::net::IpAddress address;
    std::uint16_t port = 0;
};

//----------------------------------------------------------------//
/* CLASS */

// Owns its descriptor, always non blocking
class Socket {
    private:
        int _fd = -1;

    public:
        // ---------- Pre-Function -------- //
        /* factory: throw SocketInit */
        _nodiscard static x::net::Socket listen(const std::string& address, const std::uint16_t port, const int backlog = 64);
        _nodiscard static x::net::Socket connect(const std::string& host, const std::uint16_t port, const std::chrono::milliseconds timeout); // name or address
        _nodiscard static x::net::Socket udp(const std::string& address, const std::uint16_t port, const bool shared = false); // broadcast allowed

        /* traffic */
        _nodiscard std::optional<x::net::Socket> accept(x::net::Peer& peer); // nullopt: nobody waiting
        _hot x::net::Io read(std::string& into, const std::size_t limit = 65536); // appended
        _hot x::net::Io write(std::string_view data, std::size_t& written);
        bool sendTo(const x::net::IpAddress& address, const std::uint16_t port, std::string_view data);
        x::net::Io receiveFrom(std::string& data, x::net::Peer& from, const std::size_t limit = 65536);
        void shutdown(void); // no more writing
        void close(void) noexcept;

        /* getter */
        _nodiscard std::uint16_t port(void) const; // local
        _nodiscard std::string peerAddress(void) const; // of the other side, "": not connected

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline int fd(void) const     {return this->_fd;};
        _nodiscard inline bool valid(void) const {return this->_fd >= 0;};

        // ------------ Operator ---------- //
        Socket& operator=(Socket&& other) noexcept;

        // ---------- Constructor --------- //
        explicit Socket(const int fd = -1): _fd{fd} { /* Nothing */ };
        Socket(Socket&& other) noexcept: _fd{other._fd} {other._fd = -1;};

        // ----------- Destructor --------- //
        ~Socket() {this->close();};
};

} // namespace end

#endif /* X_NET_SOCKET_H */
