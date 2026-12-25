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
##  @file Socket.cpp

File Description:
##  Non blocking TCP and UDP sockets
\**************************************************************/

#define _Exception
#define _Attribute
#define _Platform
#include <utils/utils.hpp>
#include "x/net/platform/system.hpp"
#include "x/net/socket/Socket.hpp"
#include <algorithm>
#include <cstring>
#include <memory>

using AddressList = std::unique_ptr<addrinfo, void (*)(addrinfo*)>;

_nodiscard static AddressList resolve(const std::string& host, const std::uint16_t port, const int type, const int flags)
{
    addrinfo hints{};
    addrinfo* list = nullptr;
    const std::string service = std::to_string(port);

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = type;
    hints.ai_flags = flags;
    if (utils::platform::getaddrinfo(host.c_str(), service.c_str(), &hints, &list) != 0) list = nullptr;
    return {list, [](addrinfo* entry) {utils::platform::freeaddrinfo(entry);}};
}

_nodiscard static socklen_t to_native(const x::net::IpAddress& address, const std::uint16_t port, sockaddr_storage& storage)
{
    std::memset(&storage, 0, sizeof(storage));
    if (address.isV4()) {
        sockaddr_in* native = reinterpret_cast<sockaddr_in*>(&storage); // xstyle: ignore LU-SOCKET - libx is the socket layer

        native->sin_family = AF_INET;
        native->sin_port = htons(port);
        std::memcpy(&native->sin_addr, address.bytes().data(), 4);
        return sizeof(sockaddr_in);
    }

    sockaddr_in6* native = reinterpret_cast<sockaddr_in6*>(&storage);

    native->sin6_family = AF_INET6;
    native->sin6_port = htons(port);
    std::memcpy(&native->sin6_addr, address.bytes().data(), 16);
    return sizeof(sockaddr_in6);
}

_nodiscard static x::net::Peer from_native(const sockaddr_storage& storage)
{
    if (storage.ss_family == AF_INET) {
        const sockaddr_in* native = reinterpret_cast<const sockaddr_in*>(&storage);

        return {x::net::IpAddress::fromBytes(reinterpret_cast<const std::uint8_t*>(&native->sin_addr), true), ntohs(native->sin_port)};
    }

    const sockaddr_in6* native = reinterpret_cast<const sockaddr_in6*>(&storage);

    return {x::net::IpAddress::fromBytes(native->sin6_addr.s6_addr, false), ntohs(native->sin6_port)};
}

static void no_delay(const int fd)
{
    const int yes = 1;

    (void)utils::platform::setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof(yes));
}

_nodiscard x::net::Socket x::net::Socket::listen(const std::string& address, const std::uint16_t port, const int backlog)
{
    const AddressList list = resolve(address, port, SOCK_STREAM, AI_PASSIVE | AI_NUMERICHOST);

    for (const addrinfo* it = list.get(); it; it = it->ai_next) {
        x::net::Socket socket(x::net::platform::socket(it->ai_family, it->ai_socktype, it->ai_protocol));

        if (!socket.valid() || !x::net::platform::prepare(socket.fd())) continue;
        x::net::platform::reuse_address(socket.fd());
        if (it->ai_family == AF_INET6) x::net::platform::dual_stack(socket.fd());
        if (utils::platform::bind(socket.fd(), it->ai_addr, static_cast<socklen_t>(it->ai_addrlen)) != 0) continue;
        if (utils::platform::listen(socket.fd(), backlog) == 0) return socket;
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::SocketInit, "Cannot listen on " + address + " port " + std::to_string(port));
}

// Non blocking connection, `timeout` at most
_nodiscard static bool connect_within(const int fd, const addrinfo& target, const std::chrono::steady_clock::time_point deadline)
{
    if (utils::platform::connect(fd, target.ai_addr, static_cast<socklen_t>(target.ai_addrlen)) == 0) return true;
    if (!x::net::platform::connect_pending()) return false;

    pollfd ready{};
    const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());

    ready.fd = fd;
    ready.events = POLLOUT;
    if (utils::platform::poll(&ready, 1, static_cast<int>(std::max<long long>(left.count(), 0))) <= 0) return false;
    return x::net::platform::socket_error(fd) == 0;
}

_nodiscard x::net::Socket x::net::Socket::connect(const std::string& host, const std::uint16_t port, const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;
    const AddressList list = resolve(host, port, SOCK_STREAM, 0);

    for (const addrinfo* it = list.get(); it; it = it->ai_next) {
        x::net::Socket socket(x::net::platform::socket(it->ai_family, it->ai_socktype, it->ai_protocol));

        if (!socket.valid() || !x::net::platform::prepare(socket.fd())) continue;
        if (!connect_within(socket.fd(), *it, deadline)) continue;
        no_delay(socket.fd());
        return socket;
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::SocketInit, "Cannot connect to " + host + " port " + std::to_string(port));
}

_nodiscard x::net::Socket x::net::Socket::udp(const std::string& address, const std::uint16_t port, const bool shared)
{
    const AddressList list = resolve(address, port, SOCK_DGRAM, AI_PASSIVE | AI_NUMERICHOST);

    for (const addrinfo* it = list.get(); it; it = it->ai_next) {
        x::net::Socket socket(x::net::platform::socket(it->ai_family, it->ai_socktype, it->ai_protocol));
        const int yes = 1;

        if (!socket.valid() || !x::net::platform::prepare(socket.fd())) continue;
        if (shared) x::net::platform::share_port(socket.fd());
        if (it->ai_family == AF_INET) (void)utils::platform::setsockopt(socket.fd(), SOL_SOCKET, SO_BROADCAST, &yes, sizeof(yes));
        if (utils::platform::bind(socket.fd(), it->ai_addr, static_cast<socklen_t>(it->ai_addrlen)) == 0) return socket;
    }
    throw utils::exception::ErrorException(utils::exception::InternalCode::SocketInit, "Cannot bind UDP " + address + " port " + std::to_string(port));
}

_nodiscard std::optional<x::net::Socket> x::net::Socket::accept(x::net::Peer& peer)
{
    sockaddr_storage storage{};
    socklen_t size = sizeof(storage);
    x::net::Socket socket(x::net::platform::accept(this->_fd, reinterpret_cast<sockaddr*>(&storage), &size));

    if (!socket.valid()) return std::nullopt;
    no_delay(socket.fd());
    peer = from_native(storage);
    return socket;
}

_hot x::net::Io x::net::Socket::read(std::string& into, const std::size_t limit)
{
    const std::size_t before = into.size();

    into.resize(before + limit);

    const ssize_t size = utils::platform::recv(this->_fd, into.data() + before, limit, 0);

    into.resize(before + (size > 0 ? static_cast<std::size_t>(size) : 0));
    if (size > 0) return x::net::Io::Done;
    if (size < 0 && x::net::platform::would_block()) return x::net::Io::Later;
    return x::net::Io::Gone;
}

_hot x::net::Io x::net::Socket::write(std::string_view data, std::size_t& written)
{
    written = 0;
    while (written < data.size()) {
        const ssize_t size = utils::platform::send(this->_fd, data.data() + written, data.size() - written, x::net::platform::send_flags());

        if (size < 0) return x::net::platform::would_block() ? x::net::Io::Later : x::net::Io::Gone;
        written += static_cast<std::size_t>(size);
    }
    return x::net::Io::Done;
}

bool x::net::Socket::sendTo(const x::net::IpAddress& address, const std::uint16_t port, std::string_view data)
{
    sockaddr_storage storage{};
    const socklen_t size = to_native(address, port, storage);

    return ::sendto(this->_fd, data.data(), static_cast<int>(data.size()), x::net::platform::send_flags(), reinterpret_cast<const sockaddr*>(&storage), size) >= 0;
}

x::net::Io x::net::Socket::receiveFrom(std::string& data, x::net::Peer& from, const std::size_t limit)
{
    sockaddr_storage storage{};
    socklen_t length = sizeof(storage);

    data.resize(limit);

    const ssize_t size = ::recvfrom(this->_fd, data.data(), static_cast<int>(data.size()), 0, reinterpret_cast<sockaddr*>(&storage), &length);

    data.resize(size > 0 ? static_cast<std::size_t>(size) : 0);
    if (size < 0) return x::net::platform::would_block() ? x::net::Io::Later : x::net::Io::Gone;
    from = from_native(storage);
    return x::net::Io::Done;
}

void x::net::Socket::shutdown(void) // xstyle: ignore CPP-SINGLE-STATEMENT (platform call of a private header)
{
    if (this->valid()) x::net::platform::shutdown_write(this->_fd);
}

void x::net::Socket::close(void) noexcept
{
    if (this->_fd >= 0) (void)utils::platform::close(this->_fd);
    this->_fd = -1;
}

_nodiscard std::uint16_t x::net::Socket::port(void) const
{
    sockaddr_storage storage{};
    socklen_t size = sizeof(storage);

    if (utils::platform::getsockname(this->_fd, reinterpret_cast<sockaddr*>(&storage), &size) != 0) return 0;
    return from_native(storage).port;
}

_nodiscard std::string x::net::Socket::peerAddress(void) const
{
    sockaddr_storage storage{};
    socklen_t size = sizeof(storage);

    if (utils::platform::getpeername(this->_fd, reinterpret_cast<sockaddr*>(&storage), &size) != 0) return "";
    return from_native(storage).address.text();
}

x::net::Socket& x::net::Socket::operator=(Socket&& other) noexcept
{
    if (this == &other) return *this;
    this->close();
    this->_fd = other._fd;
    other._fd = -1;
    return *this;
}
