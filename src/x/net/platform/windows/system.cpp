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
#include <iphlpapi.h>
#include <windows.h>
#include <cerrno>

_nodiscard bool x::net::platform::prepare(const int fd)
{
    u_long enabled = 1;

    // Only the standard handles are inherited: nothing to set for the programs run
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

_nodiscard bool x::net::platform::would_block(void) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return errno == EAGAIN || errno == EWOULDBLOCK || ::WSAGetLastError() == WSAEWOULDBLOCK;
}

_nodiscard bool x::net::platform::connect_pending(void) // xstyle: ignore CPP-SINGLE-STATEMENT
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

_nodiscard int x::net::platform::send_flags(void) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return 0;
}

void x::net::platform::shutdown_write(const int fd) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    (void)::shutdown(static_cast<SOCKET>(fd), SD_SEND);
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
                found.push_back({name, x::net::IpAddress::fromBytes(reinterpret_cast<const std::uint8_t*>(&reinterpret_cast<const sockaddr_in*>(address)->sin_addr), true)}); // xstyle: ignore LU-SOCKET
            } else if (address->sa_family == AF_INET6) {
                found.push_back({name, x::net::IpAddress::fromBytes(reinterpret_cast<const sockaddr_in6*>(address)->sin6_addr.s6_addr, false)});
            }
        }
    }
    return found;
}
