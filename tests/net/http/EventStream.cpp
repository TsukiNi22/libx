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
##  @file EventStream.cpp

File Description:
##  Unit tests of the events streams of Server
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/net/socket/Socket.hpp"
#include "x/testkit/net/fake.hpp"
#include "x/net/http/Server.hpp"
#include <gtest/gtest.h>
#include <atomic>
#include <memory>
#include <mutex>

/* ------------------------------- EventStream ------------------------------- */

class EventStreamTest: public ::testing::Test {
    protected:
        std::mutex _lock;
        std::shared_ptr<x::net::EventStream> _stream; // the last one opened
        std::atomic<int> _closed = 0;
        x::net::Loop _loop;
        std::unique_ptr<x::net::Server> _server = std::make_unique<x::net::Server>(this->_loop);

        // A client asking for the events, its stream opened by the server
        _nodiscard x::net::Socket subscribe(std::string& received)
        {
            x::net::Socket client = x::net::Socket::connect("127.0.0.1", this->_server->port(), std::chrono::seconds(5));
            std::size_t written = 0;

            EXPECT_EQ(client.write("GET /events HTTP/1.1\r\n\r\n", written), x::net::Io::Done);
            EXPECT_TRUE(read_until(client, received, "\r\n\r\n"));
            EXPECT_TRUE(x::testkit::wait_for([this] {return this->stream() != nullptr;}));
            return client;
        }

        _nodiscard static bool read_until(x::net::Socket& socket, std::string& received, std::string_view expected)
        {
            return x::testkit::wait_for([&] {
                socket.read(received);
                return received.find(expected) != std::string::npos;
            });
        }

        _nodiscard std::shared_ptr<x::net::EventStream> stream(void)
        {
            const std::lock_guard held(this->_lock);

            return this->_stream;
        }

        void SetUp(void) override
        {
            x::net::ServerOptions options;

            options.eventBacklog = 4096;
            this->_server->events("/events", [this](std::shared_ptr<x::net::EventStream> stream, const x::net::Request&) {
                const std::lock_guard held(this->_lock);

                stream->onClose([this] {++this->_closed;});
                this->_stream = std::move(stream);
            }, [](const x::net::Request& request) {return request.query != "no";});
            this->_loop.start();
            this->_server->listen(options);
        }
};

TEST_F(EventStreamTest, Sends)
{
    std::string received;
    x::net::Socket client = this->subscribe(received);

    ASSERT_NE(this->stream(), nullptr);
    EXPECT_NE(received.find("Content-Type: text/event-stream"), std::string::npos);
    EXPECT_EQ(received.find("Content-Length"), std::string::npos);
    EXPECT_TRUE(this->stream()->send("note", "a\r\nb\nc", "7"));
    EXPECT_TRUE(read_until(client, received, "event: note\nid: 7\ndata: a\ndata: b\ndata: c\n\n"));
    EXPECT_TRUE(this->stream()->send("", ""));
    EXPECT_TRUE(this->stream()->ping());
    EXPECT_TRUE(read_until(client, received, "data: \n\n: ping\n\n"));
    EXPECT_FALSE(this->stream()->send("two\nlines", "x"));
    EXPECT_FALSE(this->stream()->send("x", "x", "1\r2"));
    EXPECT_TRUE(this->stream()->open());
}

TEST_F(EventStreamTest, ClosedByTheServer)
{
    std::string received;
    x::net::Socket client = this->subscribe(received);

    ASSERT_NE(this->stream(), nullptr);
    this->stream()->close();
    EXPECT_FALSE(this->stream()->open());
    EXPECT_FALSE(this->stream()->send("", "late"));
    EXPECT_TRUE(x::testkit::wait_for([&] {return client.read(received) == x::net::Io::Gone;}));
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_closed == 1;}));
}

TEST_F(EventStreamTest, ClientLeaves)
{
    std::string received;
    x::net::Socket client = this->subscribe(received);

    ASSERT_NE(this->stream(), nullptr);
    client.close();
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_closed == 1;}));
    EXPECT_FALSE(this->stream()->open());
}

TEST_F(EventStreamTest, ClientNotReading)
{
    std::string received;
    x::net::Socket client = this->subscribe(received);
    const std::string large(65536, 'x');

    ASSERT_NE(this->stream(), nullptr);
    EXPECT_TRUE(x::testkit::wait_for([&] {return !this->stream()->send("", large);}, std::chrono::seconds(20)));
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_closed == 1;}));
}

TEST_F(EventStreamTest, ServerGone)
{
    std::string received;
    x::net::Socket client = this->subscribe(received);
    const std::shared_ptr<x::net::EventStream> stream = this->stream();
    int late = 0;

    ASSERT_NE(stream, nullptr);
    this->_server.reset();
    EXPECT_EQ(this->_closed, 1);
    EXPECT_FALSE(stream->open());
    EXPECT_FALSE(stream->send("", "late"));
    EXPECT_FALSE(stream->ping());
    stream->close();
    stream->onClose([&late] {++late;});
    EXPECT_EQ(late, 1); // already closed
}

TEST_F(EventStreamTest, RefusedAndHead)
{
    const std::uint16_t port = this->_server->port();
    const std::string head = x::testkit::exchange(port, "HEAD /events HTTP/1.1\r\n\r\n");

    EXPECT_TRUE(x::testkit::exchange(port, "GET /events?no HTTP/1.1\r\nConnection: close\r\n\r\n").starts_with("HTTP/1.1 403 "));
    EXPECT_TRUE(head.starts_with("HTTP/1.1 200 "));
    EXPECT_TRUE(head.ends_with("\r\n\r\n"));
    EXPECT_EQ(this->stream(), nullptr);
}
