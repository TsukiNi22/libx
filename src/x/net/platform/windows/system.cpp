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
##  Windows side of the socket calls of x::net
\**************************************************************/

#define _Attribute
#define _Platform
#include <utils/utils.hpp>
#include "x/net/platform/system.hpp"
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <cerrno>

_nodiscard int x::net::platform::socket(const int family, const int type, const int protocol)
{
    // Counted by Windows: libutils starts Winsock the same way, on a function it keeps private
    static const bool started = [] {
        WSADATA data{};
        return ::WSAStartup(MAKEWORD(2, 2), &data) == 0;
    }();

    if (!started) return -1;

    const SOCKET fd = ::WSASocketW(family, type, protocol, nullptr, 0, WSA_FLAG_OVERLAPPED | WSA_FLAG_NO_HANDLE_INHERIT);

    return fd == INVALID_SOCKET ? -1 : static_cast<int>(fd); // a socket handle fits in an int
}

// The accepted socket takes after the listening one, not inherited: said again to be certain
_nodiscard int x::net::platform::accept(const int fd, sockaddr* address, socklen_t* size)
{
    const int peer = utils::platform::accept(fd, address, size);
    u_long enabled = 1;

    if (peer < 0) return -1;
    if (::SetHandleInformation(reinterpret_cast<HANDLE>(static_cast<SOCKET>(peer)), HANDLE_FLAG_INHERIT, 0) != 0
        && ::ioctlsocket(static_cast<SOCKET>(peer), FIONBIO, &enabled) == 0)
        return peer;
    (void)::closesocket(static_cast<SOCKET>(peer));
    return -1;
}

_nodiscard bool x::net::platform::prepare(const int fd)
{
    u_long enabled = 1;

    return ::ioctlsocket(static_cast<SOCKET>(fd), FIONBIO, &enabled) == 0;
}

void x::net::platform::reuse_address(const int)
{
    /* Nothing */ // SO_REUSEADDR would let another program take the port
}

void x::net::platform::share_port(const int fd)
{
    const BOOL yes = TRUE;

    (void)::setsockopt(static_cast<SOCKET>(fd), SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof(yes));
}

void x::net::platform::dual_stack(const int fd)
{
    const DWORD no = 0;

    (void)::setsockopt(static_cast<SOCKET>(fd), IPPROTO_IPV6, IPV6_V6ONLY, reinterpret_cast<const char*>(&no), sizeof(no));
}

_nodiscard bool x::net::platform::would_block(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return errno == EAGAIN || errno == EWOULDBLOCK || ::WSAGetLastError() == WSAEWOULDBLOCK;
}

_nodiscard bool x::net::platform::connect_pending(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return errno == EINPROGRESS || errno == EWOULDBLOCK || ::WSAGetLastError() == WSAEWOULDBLOCK;
}

_nodiscard int x::net::platform::socket_error(const int fd)
{
    int error = 0;
    int size = sizeof(error);

    if (::getsockopt(static_cast<SOCKET>(fd), SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&error), &size) != 0) return ::WSAGetLastError();
    return error;
}

_nodiscard int x::net::platform::send_flags(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return 0;
}

void x::net::platform::shutdown_write(const int fd) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    (void)::shutdown(static_cast<SOCKET>(fd), SD_SEND);
}

_nodiscard bool x::net::platform::restrict_socket(const std::filesystem::path&) // xstyle: ignore CPP-SINGLE-STATEMENT (no mode bits)
{
    return true; // the ACL of the folder, inherited, keeps the other accounts out
}

_nodiscard bool x::net::platform::peer_is_owner(const int) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return true; // Windows gives no identity of the peer of a local socket: the ACL above is the guard
}

_nodiscard std::optional<x::net::LocalPeer> x::net::platform::peer_of(const int fd)
{
    ULONG pid = 0;
    DWORD size = 0;

    if (::WSAIoctl(static_cast<SOCKET>(fd), SIO_AF_UNIX_GETPEERPID, nullptr, 0, &pid, sizeof(pid), &size, nullptr, nullptr) != 0) return std::nullopt;
    return x::net::LocalPeer{static_cast<long long>(pid), -1}; // no user id on Windows
}

_nodiscard bool x::net::platform::is_socket_file(const std::filesystem::path& file)
{
    const DWORD attributes = ::GetFileAttributesW(file.c_str());

    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
}

_nodiscard std::uint64_t x::net::platform::file_identity(const std::filesystem::path&) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return 0; // a socket file has no handle to ask
}

_nodiscard static std::string utf8(const wchar_t* text)
{
    const int size = ::WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    std::string result(size > 0 ? static_cast<std::size_t>(size - 1) : 0, '\0');

    if (!result.empty()) (void)::WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), size, nullptr, nullptr);
    return result;
}

_nodiscard std::vector<x::net::Interface> x::net::platform::interfaces(void)
{
    constexpr ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    std::vector<x::net::Interface> found;
    std::vector<char> buffer(16 * 1024);
    ULONG size = static_cast<ULONG>(buffer.size());
    ULONG result = ERROR_BUFFER_OVERFLOW;

    for (int i = 0; i < 3 && result == ERROR_BUFFER_OVERFLOW; ++i) {
        buffer.resize(size);
        result = ::GetAdaptersAddresses(AF_UNSPEC, flags, nullptr, reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.data()), &size);
    }
    if (result != NO_ERROR) return found;
    for (const IP_ADAPTER_ADDRESSES* it = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.data()); it; it = it->Next) {
        if (it->OperStatus != IfOperStatusUp) continue;

        const std::string name = utf8(it->FriendlyName);

        for (const IP_ADAPTER_UNICAST_ADDRESS* entry = it->FirstUnicastAddress; entry; entry = entry->Next) {
            const sockaddr* address = entry->Address.lpSockaddr;

            if (address->sa_family == AF_INET) {
                found.push_back({name, x::net::IpAddress::fromBytes(reinterpret_cast<const std::uint8_t*>(&reinterpret_cast<const sockaddr_in*>(address)->sin_addr), true)}); // xstyle: ignore LU-SOCKET - libx is the socket layer
            } else if (address->sa_family == AF_INET6) {
                found.push_back({name, x::net::IpAddress::fromBytes(reinterpret_cast<const sockaddr_in6*>(address)->sin6_addr.s6_addr, false)});
            }
        }
    }
    return found;
}
