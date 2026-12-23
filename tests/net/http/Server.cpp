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
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <memory>
#include <thread>
#include <vector>
#include <mutex>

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

/* ------------------------------- answered later ------------------------------- */

TEST_F(ServerTest, AnsweredFromAnotherThread)
{
    std::mutex lock;
    std::vector<x::net::Reply> replies;

    this->_server.routeAsync("GET", "/later", [&](const x::net::Request&, x::net::Reply reply) {
        const std::lock_guard<std::mutex> held(lock);
        replies.push_back(std::move(reply));
    });
    this->_server.listen({});

    const std::uint16_t port = this->_server.port();
    std::string answer;
    {
        const std::jthread client([&] {answer = get(port, "/later");});

        ASSERT_TRUE(x::testkit::wait_for([&] {const std::lock_guard<std::mutex> held(lock); return !replies.empty();}));
        EXPECT_TRUE(get(port, "/hello").ends_with("world")); // the others are served meanwhile
        const std::lock_guard<std::mutex> held(lock);
        replies.front()(x::net::Response::text(200, "done"));
        replies.front()(x::net::Response::text(200, "again")); // only once
    }
    EXPECT_TRUE(answer.ends_with("\r\n\r\ndone"));
    EXPECT_EQ(answer.find("again"), std::string::npos);
}

TEST_F(ServerTest, ReplyDropped)
{
    this->_server.routeAsync("GET", "/forgotten", [](const x::net::Request&, x::net::Reply) {});
    this->_server.listen({});
    EXPECT_TRUE(has_status(get(this->_server.port(), "/forgotten"), 500));
}

TEST_F(ServerTest, ReplyTooLateOrAfterTheServer)
{
    x::net::Loop loop;
    std::mutex lock;
    x::net::Reply kept;
    {
        x::net::Server server(loop);
        x::net::ServerOptions options;

        options.replyTimeout = std::chrono::milliseconds(200);
        server.routeAsync("GET", "/slow", [&](const x::net::Request&, x::net::Reply reply) {
            const std::lock_guard<std::mutex> held(lock);
            kept = std::move(reply);
        });
        loop.start();
        server.listen(options);
        EXPECT_EQ(get(server.port(), "/slow"), ""); // dropped
        {
            const std::lock_guard<std::mutex> held(lock);
            ASSERT_TRUE(kept);
            kept(x::net::Response::text(200, "late"));
        }
        server.stop();
    }
    kept(x::net::Response::text(200, "later")); // ignored, nothing left to write to
    loop.stop();
}

TEST_F(ServerTest, AnswersInTheOrderOfTheRequests)
{
    std::mutex lock;
    std::vector<std::jthread> workers; // xstyle: ignore LU-THREADS (replies from other threads are what is tested)

    this->_server.routeAsync("GET", "/slow", [&](const x::net::Request&, x::net::Reply reply) {
        const std::lock_guard<std::mutex> held(lock);
        workers.emplace_back([reply = std::move(reply)] {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            reply(x::net::Response::text(200, "first"));
        });
    });
    this->_server.listen({});

    const std::string answers = x::testkit::exchange(this->_server.port(), "GET /slow HTTP/1.1\r\n\r\nGET /hello HTTP/1.1\r\nConnection: close\r\n\r\n");

    ASSERT_NE(answers.find("first"), std::string::npos);
    EXPECT_LT(answers.find("first"), answers.find("world"));
}

/* ------------------------------- files ------------------------------- */

TEST_F(ServerTest, FileInPieces)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path("data.bin");
    std::string content(3 * 1024 * 1024 + 7, '\0');

    for (std::size_t i = 0; i < content.size(); ++i)
        content[i] = static_cast<char>(i % 251);
    x::app::write_file(file, content);
    this->_server.route("GET", "/file", [&](const x::net::Request&) {return x::net::Response::fromFile(file, "application/octet-stream");});
    this->_server.route("GET", "/part", [&](const x::net::Request&) {return x::net::Response::fromFile(file, "application/octet-stream", 5, 10);});
    this->_server.listen({});

    const std::uint16_t port = this->_server.port();
    const std::string whole = get(port, "/file");

    ASSERT_TRUE(has_status(whole, 200));
    EXPECT_TRUE(whole.ends_with("\r\n\r\n" + content));
    EXPECT_TRUE(get(port, "/part").ends_with("\r\n\r\n" + content.substr(5, 10)));
    EXPECT_TRUE(get(port, "/file", "HEAD").ends_with("\r\n\r\n"));
    EXPECT_NE(get(port, "/file", "HEAD").find("Content-Length: " + std::to_string(content.size())), std::string::npos);
}

TEST_F(ServerTest, FileThatGotShorter)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path("data.bin");

    x::app::write_file(file, std::string(1000, 'a'));
    this->_server.route("GET", "/file", [&](const x::net::Request&) {
        x::net::Response response = x::net::Response::fromFile(file, "application/octet-stream");
        std::filesystem::resize_file(file, 10);
        return response;
    });
    this->_server.listen({});

    const std::string answer = get(this->_server.port(), "/file");

    EXPECT_NE(answer.find("Content-Length: 1000\r\n"), std::string::npos);
    EXPECT_LT(answer.size() - answer.find("\r\n\r\n") - 4, 1000U); // cut, never padded
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_server.connections() == 0;}));
}
