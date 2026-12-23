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
##  @file TcpChannel.cpp

File Description:
##  Loopback connection over the sockets of x::net
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/web/TcpChannel.hpp"
#include <algorithm>
#include <string>
#include <thread>

static constexpr std::chrono::milliseconds CONNECT_TIMEOUT{5000};
static constexpr std::chrono::milliseconds STEP{1}; // a socket of x::net never blocks

x::testkit::TcpChannel::TcpChannel(const std::uint16_t port)
: _socket{x::net::Socket::connect("127.0.0.1", port, CONNECT_TIMEOUT)}
{
    /* Nothing */
}

void x::testkit::TcpChannel::send(std::string_view bytes)
{
    while (!bytes.empty()) {
        std::size_t written = 0;
        const x::net::Io state = this->_socket.write(bytes, written);

        if (state == x::net::Io::Gone)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "the connection is closed");
        bytes.remove_prefix(written);
        if (state == x::net::Io::Later) std::this_thread::sleep_for(STEP);
    }
}

std::size_t x::testkit::TcpChannel::receive(std::span<char> out, const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;
    std::string received;

    while (true) {
        const x::net::Io state = this->_socket.read(received, out.size());

        if (state == x::net::Io::Done) break;
        if (state == x::net::Io::Gone)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "the connection is closed");
        if (std::chrono::steady_clock::now() >= deadline) return 0;
        std::this_thread::sleep_for(STEP);
    }
    (void)std::ranges::copy(received, out.begin());
    return received.size();
}
