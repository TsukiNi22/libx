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
##  Unit tests of Socket
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/socket/Socket.hpp"
#include "x/testkit/net/fake.hpp"
#include <gtest/gtest.h>
#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#else
    #include <fcntl.h>
#endif

/* ------------------------------- Socket ------------------------------- */

_nodiscard static x::net::Socket accept_one(x::net::Socket& listener, x::net::Peer& peer)
{
    std::optional<x::net::Socket> accepted;

    EXPECT_TRUE(x::testkit::wait_for([&] {
        accepted = listener.accept(peer);
        return accepted.has_value();
    }));
    return accepted ? std::move(*accepted) : x::net::Socket();
}

// Whether a program started by this one would get it
_nodiscard static bool inherited(const int fd)
{
    #ifdef _WIN32
        DWORD flags = 0;

        EXPECT_NE(::GetHandleInformation(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(fd)), &flags), 0);
        return (flags & HANDLE_FLAG_INHERIT) != 0;
    #else
        return (::fcntl(fd, F_GETFD) & FD_CLOEXEC) == 0;
    #endif
}

TEST(Socket, NotInherited)
{
    x::net::Socket listener = x::net::Socket::listen("127.0.0.1", 0);
    x::net::Socket client = x::net::Socket::connect("127.0.0.1", listener.port(), std::chrono::seconds(5));
    x::net::Socket datagrams = x::net::Socket::udp("127.0.0.1", 0, false);
    x::net::Peer peer;
    x::net::Socket server = accept_one(listener, peer);

    ASSERT_TRUE(server.valid());
    EXPECT_FALSE(inherited(listener.fd()));
    EXPECT_FALSE(inherited(client.fd()));
    EXPECT_FALSE(inherited(datagrams.fd()));
    EXPECT_FALSE(inherited(server.fd()));
}

TEST(Socket, Traffic)
{
    x::net::Socket listener = x::net::Socket::listen("127.0.0.1", 0);
    x::net::Socket client = x::net::Socket::connect("127.0.0.1", listener.port(), std::chrono::seconds(5));
    x::net::Peer peer;
    x::net::Socket server = accept_one(listener, peer);
    std::string received;
    std::size_t written = 0;

    EXPECT_NE(listener.port(), 0);
    EXPECT_TRUE(peer.address.isLoopback());
    EXPECT_EQ(server.read(received), x::net::Io::Later);
    EXPECT_EQ(client.write("hello", written), x::net::Io::Done);
    EXPECT_EQ(written, 5u);
    EXPECT_TRUE(x::testkit::wait_for([&] {return server.read(received) == x::net::Io::Done;}));
    EXPECT_EQ(received, "hello");
    client.close();
    EXPECT_TRUE(x::testkit::wait_for([&] {return server.read(received) == x::net::Io::Gone;}));
    EXPECT_EQ(received, "hello");
}

TEST(Socket, Moved)
{
    x::net::Socket first = x::net::Socket::listen("127.0.0.1", 0);
    const int fd = first.fd();
    const x::net::Socket second = std::move(first);

    EXPECT_FALSE(first.valid());
    EXPECT_EQ(second.fd(), fd);
    EXPECT_FALSE(x::net::Socket().valid());
}

TEST(Socket, Udp)
{
    x::net::Socket receiver = x::net::Socket::udp("127.0.0.1", 0);
    x::net::Socket sender = x::net::Socket::udp("127.0.0.1", 0);
    const x::net::IpAddress loopback = x::net::IpAddress::parse("127.0.0.1").value_or(x::net::IpAddress{});
    std::string data;
    x::net::Peer from;

    EXPECT_TRUE(sender.sendTo(loopback, receiver.port(), "datagram"));
    EXPECT_TRUE(x::testkit::wait_for([&] {return receiver.receiveFrom(data, from) == x::net::Io::Done;}));
    EXPECT_EQ(data, "datagram");
    EXPECT_EQ(from.port, sender.port());
}

TEST(Socket, Errors)
{
    const std::uint16_t closed = x::net::Socket::listen("127.0.0.1", 0).port();

    try {
        const x::net::Socket socket = x::net::Socket::connect("127.0.0.1", closed, std::chrono::seconds(2));
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::SocketInit);
    }
    EXPECT_THROW((void)x::net::Socket::listen("not an address", 0), utils::exception::IException);
    EXPECT_THROW((void)x::net::Socket::udp("not an address", 0), utils::exception::IException);
}
