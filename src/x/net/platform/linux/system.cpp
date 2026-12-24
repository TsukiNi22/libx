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
##  @file system.cpp

File Description:
##  Linux side of the socket calls of x::net
\**************************************************************/

#define _Attribute
#define _Platform
#include <utils/utils.hpp>
#include "x/net/platform/system.hpp"
#include <sys/socket.h>
#include <sys/stat.h>
#include <ifaddrs.h>
#include <unistd.h>
#include <net/if.h>
#include <fcntl.h>
#include <cerrno>
#include <memory>

_nodiscard int x::net::platform::socket(const int family, const int type, const int protocol) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return utils::platform::socket(family, type | SOCK_CLOEXEC, protocol);
}

// accept4(): no moment where a child started by another thread gets the connection
_nodiscard int x::net::platform::accept(const int fd, sockaddr* address, socklen_t* size) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return ::accept4(fd, address, size, SOCK_CLOEXEC | SOCK_NONBLOCK);
}

_nodiscard bool x::net::platform::prepare(const int fd)
{
    const int flags = ::fcntl(fd, F_GETFL, 0);

    if (flags < 0 || ::fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) return false;
    return ::fcntl(fd, F_SETFD, FD_CLOEXEC) == 0;
}

void x::net::platform::reuse_address(const int fd)
{
    const int yes = 1;

    (void)::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
}

void x::net::platform::share_port(const int fd)
{
    const int yes = 1;

    (void)::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    (void)::setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &yes, sizeof(yes));
}

void x::net::platform::dual_stack(const int fd)
{
    const int no = 0;

    (void)::setsockopt(fd, IPPROTO_IPV6, IPV6_V6ONLY, &no, sizeof(no));
}

_nodiscard bool x::net::platform::would_block(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
}

_nodiscard bool x::net::platform::connect_pending(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return errno == EINPROGRESS || errno == EINTR;
}

_nodiscard int x::net::platform::socket_error(const int fd)
{
    int error = 0;
    socklen_t size = sizeof(error);

    if (::getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &size) != 0) return errno;
    return error;
}

_nodiscard int x::net::platform::send_flags(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return MSG_NOSIGNAL;
}

void x::net::platform::shutdown_write(const int fd) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    (void)::shutdown(fd, SHUT_WR);
}

_nodiscard bool x::net::platform::restrict_socket(const std::filesystem::path& file) // xstyle: ignore CPP-SINGLE-STATEMENT (system headers)
{
    return ::chmod(file.c_str(), S_IRUSR | S_IWUSR) == 0;
}

_nodiscard bool x::net::platform::peer_is_owner(const int fd)
{
    struct ucred credentials = {};
    socklen_t length = sizeof(credentials);

    return ::getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &credentials, &length) == 0 && credentials.uid == ::geteuid();
}

_nodiscard std::optional<x::net::LocalPeer> x::net::platform::peer_of(const int fd)
{
    struct ucred credentials = {};
    socklen_t length = sizeof(credentials);

    if (::getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &credentials, &length) != 0) return std::nullopt;
    return x::net::LocalPeer{static_cast<long long>(credentials.pid), static_cast<long long>(credentials.uid)};
}

_nodiscard bool x::net::platform::is_socket_file(const std::filesystem::path& file)
{
    struct stat status = {};

    return ::lstat(file.c_str(), &status) == 0 && S_ISSOCK(status.st_mode); // a link is not followed
}

_nodiscard std::uint64_t x::net::platform::file_identity(const std::filesystem::path& file)
{
    struct stat status = {};

    return ::lstat(file.c_str(), &status) == 0 ? static_cast<std::uint64_t>(status.st_ino) : 0;
}

_nodiscard std::vector<x::net::Interface> x::net::platform::interfaces(void)
{
    ifaddrs* list = nullptr;
    std::vector<x::net::Interface> found;

    if (::getifaddrs(&list) != 0) return found;

    const std::unique_ptr<ifaddrs, decltype(&::freeifaddrs)> guard{list, &::freeifaddrs};

    for (const ifaddrs* it = list; it; it = it->ifa_next) {
        if (!it->ifa_addr || !(it->ifa_flags & IFF_UP) || !(it->ifa_flags & IFF_RUNNING)) continue;
        if (it->ifa_addr->sa_family == AF_INET) {
            const sockaddr_in* address = reinterpret_cast<const sockaddr_in*>(it->ifa_addr); // xstyle: ignore LU-SOCKET - libx is the socket layer

            found.push_back({it->ifa_name, x::net::IpAddress::fromBytes(reinterpret_cast<const std::uint8_t*>(&address->sin_addr), true)});
        } else if (it->ifa_addr->sa_family == AF_INET6) {
            const sockaddr_in6* address = reinterpret_cast<const sockaddr_in6*>(it->ifa_addr);

            found.push_back({it->ifa_name, x::net::IpAddress::fromBytes(address->sin6_addr.s6_addr, false)});
        }
    }
    return found;
}
