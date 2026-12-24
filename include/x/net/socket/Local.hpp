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
##  @file Local.hpp

File Description:
##  Sockets of this computer (AF_UNIX) between the programs of one account: a daemon and its clients
\**************************************************************/

#ifndef X_NET_LOCAL_H
    #define X_NET_LOCAL_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _cold, _nodiscard
    #include "Socket.hpp"       // x::net::Socket
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <utility>          // std::move
    #include <cstddef>          // std::size_t
    #include <cstdint>          // std::uint64_t
    #include <chrono>           // std::chrono::milliseconds
    #include <string>           // std::string

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// The program at the other end of a local socket
struct LocalPeer {
    long long pid = -1; // -1: the system does not tell
    long long uid = -1; // -1: Windows
};

//----------------------------------------------------------------//
/* CLASS */

// One connected side of a local socket; nothing blocks unless a timeout says so
class LocalStream {
    private:
        x::net::Socket _socket;
        std::string _pending; // not sent yet

    public:
        // ---------- Pre-Function -------- //
        // Queues and sends what can be; false: the other side is gone
        _hot _nodiscard bool send(std::string_view bytes);
        _hot _nodiscard bool flush(void);
        // Waits until everything is sent; false: gone or not sent in time
        _nodiscard bool drain(const std::chrono::milliseconds timeout);
        // Appends what arrived, waits at most `timeout` for it; false: closed
        _hot _nodiscard bool receive(std::string& out, const std::chrono::milliseconds timeout);
        _nodiscard std::optional<x::net::LocalPeer> peer(void) const; // nullopt: not connected any more

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::size_t pending(void) const {return this->_pending.size();};
        _nodiscard inline int fd(void) const              {return this->_socket.fd();}; // for a poll or a x::net::Loop

        // ---------- Constructor --------- //
        explicit LocalStream(x::net::Socket socket): _socket{std::move(socket)} { /* Nothing */ };
};

/*
 * A socket file only the account of this program can use: its mode, and the account of each peer is checked.
 * Put it in a folder of the user (x::app::Paths). On Windows the ACL of that folder is the only guard
*/
class LocalListener {
    private:
        std::filesystem::path _file;
        x::net::Socket _socket;
        std::uint64_t _identity = 0; // of the file bound, not to remove the one of a later listener

    public:
        // ---------- Pre-Function -------- //
        // nullopt: nobody waiting (or a peer of another account, refused)
        _nodiscard std::optional<x::net::LocalStream> accept(void);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline int fd(void) const {return this->_socket.fd();};

        // ------------ Operator ---------- //
        LocalListener& operator=(const LocalListener& other) = delete;

        // ---------- Constructor --------- //
        /*
         * A socket left by a killed program is replaced. Throws InvalidAction when a program already listens
         * there or the file is not a socket, InvalidArgument when the path is too long (about 100 bytes)
        */
        _cold explicit LocalListener(std::filesystem::path file);
        LocalListener(const LocalListener& other) = delete;

        // ----------- Destructor --------- //
        ~LocalListener(); // removes the file of the socket
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// nullopt: nobody listens there, or who does is another account. Throws InvalidArgument for a path too long
_nodiscard std::optional<x::net::LocalStream> connect_local(const std::filesystem::path& file);

} // namespace end

#endif /* X_NET_LOCAL_H */
