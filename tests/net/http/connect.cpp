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
##  @file connect.cpp

File Description:
##  Unit tests of connect
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/security/checks.hpp"
#include "x/testkit/net/fake.hpp"
#include "x/net/http/Server.hpp"
#include <gtest/gtest.h>
#include <atomic>

/* ------------------------------- connect_websocket ------------------------------- */

// "" = opened, else the reason of the refusal
_nodiscard static std::string attempt(x::net::Loop& loop, const std::uint16_t port, const std::string& pin)
{
    const x::security::Context context = x::security::Context::client();
    x::net::ConnectOptions options;
    std::atomic<bool> done = false;
    std::string reason;

    options.host = "127.0.0.1";
    options.port = port;
    options.pin = pin;
    x::net::connect_websocket(loop, options, context, [&done](std::shared_ptr<x::net::WebSocket> socket) {
        socket->close();
        done = true;
    }, [&](const std::string& error) {
        reason = error;
        done = true;
    });
    EXPECT_TRUE(x::testkit::wait_for([&done] {return done.load();}));
    return reason;
}

TEST(connect, PinnedCertificate)
{
    x::net::Loop loop;
    x::net::Server server(loop);
    std::atomic<int> upgrades = 0;
    const std::string pin = x::security::certificate_fingerprint(x::testkit::test_identity().certificate);

    server.websocket("/ws", [&upgrades](std::shared_ptr<x::net::WebSocket>, const x::net::Request&) {++upgrades;});
    server.listen({}, std::make_shared<x::security::Context>(x::security::Context::server(x::testkit::test_identity())));
    loop.start();
    EXPECT_EQ(attempt(loop, server.port(), pin), "");
    EXPECT_EQ(attempt(loop, server.port(), ""), "");
    EXPECT_EQ(attempt(loop, server.port(), std::string(32, 'x')), "The certificate of the host changed: connection refused");
    EXPECT_EQ(upgrades, 2); // nothing sent to the wrong host
    loop.stop();
}

TEST(connect, NobodyThere)
{
    x::net::Loop loop;
    const std::uint16_t closed = x::net::Socket::listen("127.0.0.1", 0).port();

    loop.start();
    EXPECT_NE(attempt(loop, closed, ""), "");
    loop.stop();
}
