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
##  @file serve.cpp

File Description:
##  Unit tests of serve_until_signal
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/process/stop.hpp"
#include "x/testkit/net/fake.hpp"
#include "x/net/http/serve.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <string>

using namespace std::chrono_literals;

/* ------------------------------- serve_until_signal ------------------------------- */

TEST(serve_until_signal, ServesTicksThenStops)
{
    x::net::Loop loop;
    x::net::Server server(loop);
    std::string answer;
    std::uint16_t port = 0;
    int ticks = 0;

    server.route("GET", "/hello", [](const x::net::Request&) {return x::net::Response::text(200, "world");});
    x::app::request_stop(); // an earlier request is forgotten
    x::net::serve_until_signal(loop, server, {}, [&] {
        port = server.port();
        answer = x::testkit::exchange(port, "GET /hello HTTP/1.1\r\nConnection: close\r\n\r\n");
    }, nullptr, [&] {
        if (++ticks == 3) x::app::request_stop();
    }, 5ms);

    EXPECT_TRUE(answer.ends_with("world"));
    EXPECT_EQ(ticks, 3);
    EXPECT_EQ(server.port(), 0);
    EXPECT_FALSE(x::testkit::port_open("127.0.0.1", port));
    x::app::catch_stop();
}

TEST(serve_until_signal, RefusedAddress)
{
    x::net::Loop loop;
    x::net::Server server(loop);
    x::net::ServerOptions options;

    options.address = "0.0.0.0"; // no TLS: loopback only
    EXPECT_THROW(x::net::serve_until_signal(loop, server, options), utils::exception::IException);
}
