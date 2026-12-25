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
##  @file fake.cpp

File Description:
##  Fake network of a test: loopback exchanges, fake programs, open ports
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/socket/interfaces.hpp"
#include "x/security/tls/Session.hpp"
#include "x/net/socket/Socket.hpp"
#include "x/testkit/net/fake.hpp"
#include <optional>
#include <thread>

_nodiscard static std::optional<x::net::Socket> open(const std::string& address, const std::uint16_t port, const std::chrono::milliseconds timeout)
{
    try {
        return x::net::Socket::connect(address, port, timeout);
    } catch (const std::exception&) {
        return std::nullopt; // utils::exception::IException included
    }
}

static void back_off(void)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
}

_nodiscard static bool write_all(x::net::Socket& socket, std::string_view data, const std::chrono::steady_clock::time_point deadline)
{
    while (!data.empty()) {
        std::size_t written = 0;
        const x::net::Io io = socket.write(data, written);

        data.remove_prefix(written);
        if (io == x::net::Io::Gone || std::chrono::steady_clock::now() > deadline) return false;
        if (io == x::net::Io::Later) back_off();
    }
    return true;
}

_nodiscard std::string x::testkit::exchange(const std::uint16_t port, std::string_view request, const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;
    std::optional<x::net::Socket> socket = open("127.0.0.1", port, timeout);
    std::string answer;

    if (!socket) return answer;
    (void)write_all(*socket, request, deadline); // a refused request still has an answer to read
    while (std::chrono::steady_clock::now() < deadline) {
        const x::net::Io io = socket->read(answer);

        if (io == x::net::Io::Gone) break;
        if (io == x::net::Io::Later) back_off();
    }
    return answer;
}

_nodiscard std::string x::testkit::tls_exchange(const std::uint16_t port, std::string_view request, const std::chrono::milliseconds timeout, std::string_view serverName)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;
    std::optional<x::net::Socket> socket = open("127.0.0.1", port, timeout);
    std::string answer;

    if (!socket) return answer;

    const x::security::Context context = x::security::Context::client();
    x::security::Session session(context, serverName);

    (void)session.send(request); // kept until the handshake is done
    while (std::chrono::steady_clock::now() < deadline) {
        const std::string output = session.take();

        if (!output.empty() && !write_all(*socket, output, deadline)) break;

        std::string network;
        const x::net::Io io = socket->read(network);

        if (!network.empty() && !session.feed(network, answer)) break;
        if (io == x::net::Io::Gone) break;
        if (io == x::net::Io::Later) back_off();
    }
    return answer;
}

_nodiscard bool x::testkit::port_open(const std::string& address, const std::uint16_t port) // xstyle: ignore CPP-SINGLE-STATEMENT (open is private to this file)
{
    return open(address, port, std::chrono::milliseconds(500)).has_value();
}

_nodiscard std::vector<std::string> x::testkit::reachable_from_network(const std::uint16_t port)
{
    std::vector<std::string> reachable;

    for (const x::net::Interface& interface: x::net::interfaces()) {
        const x::net::IpAddress& address = interface.address;

        // A link local IPv6 address needs its interface to be reached: not tried
        if (address.isLoopback() || (!address.isV4() && address.text().starts_with("fe80"))) continue;
        if (x::testkit::port_open(address.text(), port)) reachable.push_back(address.text());
    }
    return reachable;
}

_nodiscard bool x::testkit::wait_for(const std::function<bool(void)>& condition, const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + timeout;

    while (!condition()) {
        if (std::chrono::steady_clock::now() >= deadline) return false;
        back_off();
    }
    return true;
}
