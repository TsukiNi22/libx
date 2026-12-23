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
##  Unit tests of fake
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/net/socket/Socket.hpp"
#include "x/testkit/net/fake.hpp"
#include <gtest/gtest.h>
#include <cstdlib>
#include <thread>

/* ------------------------------- fake ------------------------------- */

TEST(fake, WaitFor)
{
    int calls = 0;

    EXPECT_TRUE(x::testkit::wait_for([&calls] {return ++calls == 3;}));
    EXPECT_FALSE(x::testkit::wait_for([] {return false;}, std::chrono::milliseconds(20)));
}

TEST(fake, Exchange)
{
    x::net::Socket listener = x::net::Socket::listen("127.0.0.1", 0);
    std::jthread server([&listener] {
        x::net::Peer peer;
        std::optional<x::net::Socket> client;
        std::string request;
        std::size_t written = 0;

        if (!x::testkit::wait_for([&] {return (client = listener.accept(peer)).has_value();})) return;
        if (!x::testkit::wait_for([&] {
            (void)client->read(request);
            return request == "question";
        })) return;
        (void)client->write("answer", written);
    });

    EXPECT_EQ(x::testkit::exchange(listener.port(), "question"), "answer");
}

TEST(fake, Ports)
{
    x::net::Socket listener = x::net::Socket::listen("127.0.0.1", 0);
    const std::uint16_t port = listener.port();

    EXPECT_TRUE(x::testkit::port_open("127.0.0.1", port));
    EXPECT_TRUE(x::testkit::reachable_from_network(port).empty()); // loopback only
    listener.close();
    EXPECT_FALSE(x::testkit::port_open("127.0.0.1", port));
    EXPECT_EQ(x::testkit::exchange(port, "x", std::chrono::milliseconds(500)), "");
}

TEST(fake, Program)
{
    #ifdef _WIN32
        GTEST_SKIP() << "POSIX shell";
    #endif
    x::testkit::Sandbox sandbox;

    x::testkit::fake_program(sandbox, "xfake-program", "exit 7");

    const int status = std::system("xfake-program; test $? -eq 7"); // 0: found on PATH and run

    EXPECT_EQ(status, 0);
    EXPECT_TRUE(std::filesystem::exists(sandbox.path("bin") / "xfake-program"));
}
