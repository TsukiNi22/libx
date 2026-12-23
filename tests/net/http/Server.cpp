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
##  @file Server.cpp

File Description:
##  Unit tests of Server
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/security/checks.hpp"
#include "x/testkit/net/fake.hpp"
#include "x/net/http/Server.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Server ------------------------------- */

_nodiscard static std::string get(const std::uint16_t port, const std::string& target, const std::string& method = "GET")
{
    return x::testkit::exchange(port, method + " " + target + " HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n");
}

_nodiscard static bool has_status(const std::string& answer, const int status)
{
    return answer.starts_with("HTTP/1.1 " + std::to_string(status) + " ");
}

class ServerTest: public ::testing::Test {
    protected:
        x::net::Loop _loop;
        x::net::Server _server{this->_loop};

        void SetUp(void) override
        {
            this->_server.route("GET", "/hello", [](const x::net::Request&) {return x::net::Response::text(200, "world");});
            this->_server.route("POST", "/echo", [](const x::net::Request& request) {return x::net::Response::text(200, request.body);});
            this->_server.route("GET", "/files/*", [](const x::net::Request& request) {return x::net::Response::text(200, request.path);});
            this->_server.route("GET", "/broken", [](const x::net::Request&) -> x::net::Response {
                throw utils::exception::ErrorException(utils::exception::InternalCode::Undefined, "boom");
            });
            this->_loop.start();
        }
};

TEST_F(ServerTest, Routes)
{
    this->_server.listen({});

    const std::uint16_t port = this->_server.port();

    ASSERT_NE(port, 0);
    EXPECT_TRUE(get(port, "/hello").ends_with("\r\n\r\nworld"));
    EXPECT_TRUE(get(port, "/hello", "HEAD").ends_with("\r\n\r\n"));
    EXPECT_TRUE(get(port, "/files/a/b").ends_with("/files/a/b"));
    EXPECT_TRUE(has_status(get(port, "/absent"), 404));
    EXPECT_TRUE(has_status(get(port, "/hello", "DELETE"), 405));
    EXPECT_TRUE(has_status(get(port, "/broken"), 500));
    EXPECT_TRUE(x::testkit::exchange(port, "POST /echo HTTP/1.1\r\nContent-Length: 3\r\nConnection: close\r\n\r\nabc").ends_with("abc"));
    EXPECT_TRUE(x::testkit::reachable_from_network(port).empty());
}

TEST_F(ServerTest, KeptAlive)
{
    this->_server.listen({});

    const std::string answers = x::testkit::exchange(this->_server.port(), "GET /hello HTTP/1.1\r\n\r\nGET /files/x HTTP/1.1\r\nConnection: close\r\n\r\n");

    EXPECT_NE(answers.find("world"), std::string::npos);
    EXPECT_TRUE(answers.ends_with("/files/x"));
}

TEST_F(ServerTest, BadRequests)
{
    x::net::ServerOptions options;

    options.limits = {.header = 256, .body = 16};
    options.requestTimeout = std::chrono::milliseconds(200);
    this->_server.listen(options);

    const std::uint16_t port = this->_server.port();

    EXPECT_TRUE(has_status(x::testkit::exchange(port, "nonsense\r\n\r\n"), 400));
    EXPECT_TRUE(has_status(get(port, "/" + std::string(300, 'x')), 431));
    EXPECT_TRUE(has_status(x::testkit::exchange(port, "POST /echo HTTP/1.1\r\nContent-Length: 17\r\n\r\n"), 413));
    EXPECT_TRUE(has_status(x::testkit::exchange(port, "POST /echo HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n"), 501));
    EXPECT_EQ(x::testkit::exchange(port, "GET /hel"), ""); // never finished: dropped
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_server.connections() == 0;}));
}

TEST_F(ServerTest, Fallback)
{
    this->_server.fallback([](const x::net::Request&) {return x::net::Response::text(200, "fallback");});
    this->_server.listen({});
    EXPECT_TRUE(get(this->_server.port(), "/anything").ends_with("fallback"));
    EXPECT_TRUE(has_status(get(this->_server.port(), "/anything", "POST"), 405));
}

TEST_F(ServerTest, Filtered)
{
    this->_server.filter([](const x::net::IpAddress&) {return false;});
    this->_server.listen({});
    EXPECT_EQ(get(this->_server.port(), "/hello"), "");
}

TEST_F(ServerTest, FilteredBehindARelay)
{
    this->_server.filter([](const x::net::IpAddress& address) {return address.text() != "203.0.113.9";});
    this->_server.listen({});
    EXPECT_EQ(x::testkit::exchange(this->_server.port(), "GET /hello HTTP/1.1\r\nCF-Connecting-IP: 203.0.113.9\r\n\r\n"), "");
}

TEST_F(ServerTest, OverTls)
{
    this->_server.listen({}, std::make_shared<x::security::Context>(x::security::Context::server(x::testkit::test_identity())));
    EXPECT_TRUE(x::testkit::tls_exchange(this->_server.port(), "GET /hello HTTP/1.1\r\nConnection: close\r\n\r\n").ends_with("world"));
    EXPECT_EQ(get(this->_server.port(), "/hello").find("world"), std::string::npos);
}

TEST_F(ServerTest, ClearTextStaysLocal)
{
    x::net::ServerOptions options;

    options.address = "0.0.0.0";
    try {
        this->_server.listen(options);
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::SocketInit);
    }
    EXPECT_EQ(this->_server.port(), 0);
}

TEST_F(ServerTest, Stopped)
{
    this->_server.listen({});

    const std::uint16_t port = this->_server.port();

    this->_server.stop();
    EXPECT_EQ(this->_server.port(), 0);
    EXPECT_FALSE(x::testkit::port_open("127.0.0.1", port));
}
