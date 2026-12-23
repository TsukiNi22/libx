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
    #if defined(UTILS_WINDOWS)
        #include <ws2tcpip.h>               // sockaddr_in, sockaddr_in6, addrinfo, inet_pton
    #else
        #include <netinet/tcp.h>            // TCP_NODELAY
        #include <netinet/in.h>             // sockaddr_in, sockaddr_in6
        #include <arpa/inet.h>              // inet_pton, inet_ntop
        #include <netdb.h>                  // addrinfo
    #endif
    #include <vector>                       // std::vector

namespace x::net::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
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

/* machine */
_nodiscard std::vector<x::net::Interface> interfaces(void); // of the interfaces up

} // namespace end

#endif /* X_NET_PLATFORM_SYSTEM_H */
