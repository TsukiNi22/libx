//@desc: Loopback connection through the platform calls of libutils

#define _Attribute
#define _Exception
#define _Platform
#include <utils/utils.hpp>
#include "x/testkit/web/TcpChannel.hpp"
#ifndef UTILS_WINDOWS
    #include <netinet/in.h>
    #include <poll.h>
#endif
#include <algorithm>
#include <cerrno>

x::testkit::TcpChannel::TcpChannel(const std::uint16_t port)
{
    struct addrinfo hints{};
    struct addrinfo* found = nullptr;

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (utils::platform::getaddrinfo("127.0.0.1", std::to_string(port).c_str(), &hints, &found) == 0) {
        this->_fd = utils::platform::socket(found->ai_family, found->ai_socktype, found->ai_protocol);
        if (this->_fd >= 0 && utils::platform::connect(this->_fd, found->ai_addr, static_cast<socklen_t>(found->ai_addrlen)) != 0) {
            (void)utils::platform::close(this->_fd);
            this->_fd = -1;
        }
        utils::platform::freeaddrinfo(found);
    }
    if (this->_fd < 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::SocketInit, "no connection to 127.0.0.1:" + std::to_string(port));
}

x::testkit::TcpChannel::~TcpChannel()
{
    (void)utils::platform::close(this->_fd);
}

void x::testkit::TcpChannel::send(std::string_view bytes)
{
    while (!bytes.empty()) {
        const auto sent = utils::platform::send(this->_fd, bytes.data(), bytes.size(), MSG_NOSIGNAL);

        if (sent < 0 && errno == EINTR) continue;
        if (sent <= 0)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "the connection is closed");
        bytes.remove_prefix(static_cast<std::size_t>(sent));
    }
}

std::size_t x::testkit::TcpChannel::receive(std::span<char> out, const std::chrono::milliseconds timeout)
{
    struct pollfd watched{};

    watched.fd = this->_fd;
    watched.events = POLLIN;
    const int ready = utils::platform::poll(&watched, 1, static_cast<int>(std::max<std::chrono::milliseconds::rep>(timeout.count(), 0)));
    if (ready == 0 || (ready < 0 && errno == EINTR)) return 0;

    const auto received = ready < 0 ? -1 : utils::platform::recv(this->_fd, out.data(), out.size(), 0);
    if (received <= 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "the connection is closed");
    return static_cast<std::size_t>(received);
}
