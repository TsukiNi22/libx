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
##  @file system.hpp

File Description:
##  Socket calls of the system behind x::net, one version per platform
\**************************************************************/

#ifndef X_NET_PLATFORM_SYSTEM_H
    #define X_NET_PLATFORM_SYSTEM_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #define _Platform
    #include <utils/utils.hpp>              // utils::platform (sockets), UTILS_WINDOWS
    #include "x/net/socket/interfaces.hpp"  // x::net::Interface
    #include "x/net/socket/Local.hpp"       // x::net::LocalPeer
    #include <filesystem>                   // std::filesystem::path
    #include <optional>                     // std::optional
    #include <cstdint>                      // std::uint64_t
    #if defined(UTILS_WINDOWS)
        #include <ws2tcpip.h>               // sockaddr_in, sockaddr_in6, addrinfo, inet_pton
        #include <afunix.h>                 // sockaddr_un
    #else
        #include <netinet/tcp.h>            // TCP_NODELAY
        #include <netinet/in.h>             // sockaddr_in, sockaddr_in6
        #include <arpa/inet.h>              // inet_pton, inet_ntop
        #include <sys/un.h>                 // sockaddr_un
        #include <netdb.h>                  // addrinfo
    #endif
    #include <vector>                       // std::vector

namespace x::net::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
/* creation: never inherited by a program started, from the start */
_nodiscard int socket(const int family, const int type, const int protocol); // -1: none
_nodiscard int accept(const int fd, sockaddr* address, socklen_t* size); // non blocking too. -1: none
/* setup */
_nodiscard bool prepare(const int fd); // non blocking, not inherited, no SIGPIPE
void reuse_address(const int fd); // a server restarted at once
void share_port(const int fd); // several scanners of the same port
void dual_stack(const int fd); // an IPv6 socket also takes IPv4

/* state of the last call */
_nodiscard bool would_block(void);
_nodiscard bool connect_pending(void);
_nodiscard int socket_error(const int fd); // SO_ERROR, 0 = none

/* traffic */
_nodiscard int send_flags(void);
void shutdown_write(const int fd);

/* local sockets */
// The file of a socket just bound: for the user of this account only
_nodiscard bool restrict_socket(const std::filesystem::path& file);
_nodiscard bool peer_is_owner(const int fd); // the other side runs for the user of this account
_nodiscard std::optional<x::net::LocalPeer> peer_of(const int fd); // the program at the other end, nullopt: not told
_nodiscard bool is_socket_file(const std::filesystem::path& file); // of a socket, never a file of someone's data
_nodiscard std::uint64_t file_identity(const std::filesystem::path& file); // tells a file from the one replacing it

/* machine */
_nodiscard std::vector<x::net::Interface> interfaces(void); // of the interfaces up

} // namespace end

#endif /* X_NET_PLATFORM_SYSTEM_H */
