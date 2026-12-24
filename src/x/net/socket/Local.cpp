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
##  @file Local.cpp

File Description:
##  Sockets of this computer: queue of what is sent, listener file of one account
\**************************************************************/

#define _Exception
#define _Attribute
#define _Platform
#include <utils/utils.hpp>
#include "x/net/platform/system.hpp"
#include "x/net/socket/Local.hpp"
#include <system_error>
#include <cstring>
#include <array>

//----------------------------------------------------------------//
/* DEFINE */
#define X_LOCAL_BACKLOG 16
#define X_LOCAL_CONNECT 1000 // ms left to a listener to take a connection

[[noreturn]] static void refuse(const utils::exception::InternalCode code, const std::string& info)
{
    throw utils::exception::ErrorException(code, info);
}

_nodiscard static sockaddr_un address_of(const std::filesystem::path& file)
{
    sockaddr_un address = {};
    const std::string path = file.string();

    address.sun_family = AF_UNIX;
    if (path.empty() || path.size() >= sizeof(address.sun_path))
        refuse(utils::exception::InternalCode::InvalidArgument, "Path of the local socket empty or too long: " + path);
    std::memcpy(address.sun_path, path.c_str(), path.size() + 1);
    return address;
}

_nodiscard static x::net::Socket local_socket(void)
{
    x::net::Socket socket(utils::platform::socket(AF_UNIX, SOCK_STREAM, 0)); // xstyle: ignore LU-SOCKET (libutils has no local socket)

    if (!socket.valid()) refuse(utils::exception::InternalCode::SocketInit, "No local socket");
    return socket;
}

_nodiscard static bool wait_for(const int fd, const short events, const std::chrono::milliseconds timeout)
{
    pollfd entry = {};

    entry.fd = fd;
    entry.events = events;
    return utils::platform::poll(&entry, 1, static_cast<int>(timeout.count())) > 0;
}

_hot _nodiscard bool x::net::LocalStream::send(std::string_view bytes)
{
    this->_pending.append(bytes);
    return this->flush();
}

_hot _nodiscard bool x::net::LocalStream::flush(void)
{
    std::size_t written = 0;

    if (this->_pending.empty()) return this->_socket.valid();

    const x::net::Io result = this->_socket.write(this->_pending, written);

    this->_pending.erase(0, written);
    return result != x::net::Io::Gone;
}

_nodiscard bool x::net::LocalStream::drain(const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;

    while (this->flush()) {
        if (this->_pending.empty()) return true;

        const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(end - std::chrono::steady_clock::now());

        if (left.count() <= 0 || !wait_for(this->_socket.fd(), POLLOUT, left)) break;
    }
    return false;
}

_hot _nodiscard bool x::net::LocalStream::receive(std::string& out, const std::chrono::milliseconds timeout)
{
    if (!wait_for(this->_socket.fd(), POLLIN, timeout)) return true;
    return this->_socket.read(out) != x::net::Io::Gone;
}

_nodiscard std::optional<x::net::LocalPeer> x::net::LocalStream::peer(void) const
{
    if (!this->_socket.valid()) return std::nullopt;
    return x::net::platform::peer_of(this->_socket.fd());
}

_cold x::net::LocalListener::LocalListener(std::filesystem::path file)
: _file{std::move(file)}
{
    const sockaddr_un address = address_of(this->_file);
    std::error_code error;

    if (x::net::connect_local(this->_file))
        refuse(utils::exception::InternalCode::InvalidAction, "A program already listens on " + this->_file.string());
    if (std::filesystem::exists(std::filesystem::symlink_status(this->_file, error))) {
        if (!x::net::platform::is_socket_file(this->_file))
            refuse(utils::exception::InternalCode::InvalidAction, "Not a socket, left as it is: " + this->_file.string());
        std::filesystem::remove(this->_file, error); // left by a program that was killed
    }
    this->_socket = local_socket();
    if (utils::platform::bind(this->_socket.fd(), reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0)
        refuse(utils::exception::InternalCode::SocketInit, "Cannot bind the local socket " + this->_file.string());
    // Restricted before it listens: nobody connects in between
    if (!x::net::platform::restrict_socket(this->_file) || utils::platform::listen(this->_socket.fd(), X_LOCAL_BACKLOG) != 0
        || !x::net::platform::prepare(this->_socket.fd())) {
        std::filesystem::remove(this->_file, error);
        refuse(utils::exception::InternalCode::SocketInit, "Cannot listen on the local socket " + this->_file.string());
    }
    this->_identity = x::net::platform::file_identity(this->_file);
}

x::net::LocalListener::~LocalListener()
{
    std::error_code error;

    this->_socket.close();
    if (x::net::platform::file_identity(this->_file) == this->_identity) std::filesystem::remove(this->_file, error);
}

_nodiscard std::optional<x::net::LocalStream> x::net::LocalListener::accept(void)
{
    x::net::Socket peer(utils::platform::accept(this->_socket.fd(), nullptr, nullptr));

    if (!peer.valid() || !x::net::platform::prepare(peer.fd()) || !x::net::platform::peer_is_owner(peer.fd())) return std::nullopt;
    return x::net::LocalStream(std::move(peer));
}

_nodiscard std::optional<x::net::LocalStream> x::net::connect_local(const std::filesystem::path& file)
{
    const sockaddr_un address = address_of(file);
    x::net::Socket socket = local_socket();

    if (!x::net::platform::prepare(socket.fd())) return std::nullopt;
    if (utils::platform::connect(socket.fd(), reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0) {
        if (!x::net::platform::connect_pending() || !wait_for(socket.fd(), POLLOUT, std::chrono::milliseconds(X_LOCAL_CONNECT))
            || x::net::platform::socket_error(socket.fd()) != 0)
            return std::nullopt;
    }
    // Someone else listening at this path must not get what a client would send
    if (!x::net::platform::peer_is_owner(socket.fd())) return std::nullopt;
    return x::net::LocalStream(std::move(socket));
}
