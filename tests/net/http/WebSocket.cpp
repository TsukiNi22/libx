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
##  @file WebSocket.cpp

File Description:
##  Unit tests of WebSocket
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/net/fake.hpp"
#include "x/net/http/Server.hpp"
#include <gtest/gtest.h>
#include <functional>
#include <thread>
#include <atomic>
#include <mutex>

/* ------------------------------- WebSocket ------------------------------- */

class WebSocketTest: public ::testing::Test {
    protected:
        x::net::Loop _loop;
        x::net::Server _server{this->_loop};
        x::security::Context _context = x::security::Context::client();
        std::shared_ptr<x::net::WebSocket> _client;
        std::atomic<bool> _open = false;
        std::atomic<bool> _clientClosed = false;
        std::atomic<bool> _serverClosed = false;
        std::mutex _lock;
        std::string _received;

        void SetUp(void) override
        {
            this->_server.websocket("/ws", [this](std::shared_ptr<x::net::WebSocket> socket, const x::net::Request&) {
                const std::weak_ptr<x::net::WebSocket> weak = socket;

                socket->onText([weak](std::string_view text) {
                    const std::shared_ptr<x::net::WebSocket> alive = weak.lock();

                    if (!alive) return;
                    if (text == "close") alive->close(1001, "asked");
                    else alive->sendText(text);
                });
                socket->onBinary([weak](std::string_view data) {
                    if (const std::shared_ptr<x::net::WebSocket> alive = weak.lock()) alive->sendBinary(data);
                });
                socket->onClose([this] {this->_serverClosed = true;});
            }, [](const x::net::Request& request) {return request.header("user-agent") != "refused";});
            this->_server.websocket("/silent", [this](std::shared_ptr<x::net::WebSocket> socket, const x::net::Request&) {
                socket->onClose([this] {this->_serverClosed = true;});
                socket->keepAlive(std::chrono::milliseconds(100));
            });
            this->_server.listen({});
            this->_loop.start();
        }

        void TearDown(void) override
        {
            this->_loop.stop();
        }

        _nodiscard x::net::ConnectOptions options(void) const
        {
            x::net::ConnectOptions options;

            options.host = "127.0.0.1";
            options.port = this->_server.port();
            options.plain = true;
            return options;
        }

        void connect(void)
        {
            x::net::connect_websocket(this->_loop, this->options(), this->_context, [this](std::shared_ptr<x::net::WebSocket> socket) {
                const std::function<void(std::string_view)> receive = [this](std::string_view data) {
                    const std::lock_guard lock(this->_lock);

                    this->_received += data;
                };

                socket->onText(receive);
                socket->onBinary(receive);
                socket->onClose([this] {this->_clientClosed = true;});
                this->_client = socket;
                this->_open = true;
            }, [](const std::string& error) {ADD_FAILURE() << error;});
            ASSERT_TRUE(x::testkit::wait_for([this] {return this->_open.load();}));
        }

        _nodiscard std::string received(void)
        {
            const std::lock_guard lock(this->_lock);

            return this->_received;
        }

        _nodiscard std::string error(const x::net::ConnectOptions& options)
        {
            std::atomic<bool> done = false;
            std::string reason;

            x::net::connect_websocket(this->_loop, options, this->_context, [&done](std::shared_ptr<x::net::WebSocket>) {done = true;}, [&](const std::string& error) {
                reason = error;
                done = true;
            });
            EXPECT_TRUE(x::testkit::wait_for([&done] {return done.load();}));
            return reason;
        }
};

TEST_F(WebSocketTest, Echo)
{
    this->connect();
    this->_client->sendText("text ");
    this->_client->sendBinary(std::string(100000, 'b'));
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->received().size() == 100005;}));
    EXPECT_TRUE(this->received().starts_with("text b"));
    EXPECT_TRUE(this->_client->isOpen());
    this->_client->close();
    EXPECT_FALSE(this->_client->isOpen());
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_clientClosed && this->_serverClosed;}));
}

TEST_F(WebSocketTest, ASilentPeerIsDropped)
{
    // A client which opens the socket then never answers: no pong to the pings of the server
    const std::string answer = x::testkit::exchange(this->_server.port(),
        "GET /silent HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
        "Sec-WebSocket-Version: 13\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n");

    EXPECT_NE(answer.find("101"), std::string::npos);
    EXPECT_NE(answer.find(std::string("\x89\x00", 2)), std::string::npos); // the ping
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_serverClosed.load();}));
}

TEST_F(WebSocketTest, APeerWhichAnswersStays)
{
    this->connect();
    this->_client->keepAlive(std::chrono::milliseconds(200));
    std::this_thread::sleep_for(std::chrono::milliseconds(900));
    EXPECT_TRUE(this->_client->isOpen());
    this->_client->sendText("still");
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->received() == "still";}));
}

TEST_F(WebSocketTest, ClosedByTheServer)
{
    this->connect();
    this->_client->sendText("close");
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_clientClosed.load();}));
    EXPECT_FALSE(this->_client->isOpen());
}

TEST_F(WebSocketTest, Refused)
{
    x::net::ConnectOptions options = this->options();

    options.userAgent = "refused";
    EXPECT_NE(this->error(options), "");
    options = this->options();
    options.path = "/absent";
    EXPECT_NE(this->error(options), "");
    options = this->options();
    options.path = "/ws\r\nInjected: 1";
    EXPECT_EQ(this->error(options), "Invalid connection settings");
    options = this->options();
    options.host = "192.0.2.1";
    options.timeout = std::chrono::milliseconds(100);
    EXPECT_NE(this->error(options), "");
}

/* ------------------------------- Login limits ------------------------------- */

class LoginLimitsTest: public WebSocketTest {
    protected:
        std::atomic<int> _sockets = 0;

        void SetUp(void) override { /* each test listens with its own limits */ };

        // "login" admits the socket, the rest comes back
        void listen(const x::net::LoginLimits& login)
        {
            x::net::ServerOptions options;

            options.login = login;
            this->_server.websocket("/ws", [this](std::shared_ptr<x::net::WebSocket> socket, const x::net::Request&) {
                const std::weak_ptr<x::net::WebSocket> weak = socket;

                socket->onText([weak](std::string_view text) {
                    const std::shared_ptr<x::net::WebSocket> alive = weak.lock();

                    if (!alive) return;
                    if (text == "login") alive->admit();
                    alive->sendText(text);
                });
                socket->onBinary([weak](std::string_view data) {
                    if (const std::shared_ptr<x::net::WebSocket> alive = weak.lock()) alive->sendBinary(data);
                });
                ++this->_sockets;
                socket->onClose([this] {--this->_sockets;});
            });
            this->_server.listen(options);
            this->_loop.start();
        }

        void login(void)
        {
            const std::size_t before = this->received().size();

            this->_client->sendText("login");
            ASSERT_TRUE(x::testkit::wait_for([&] {return this->received().size() == before + 5;}));
        }

        void open(void)
        {
            this->_open = false;
            this->_clientClosed = false;
            this->connect();
        }

        _nodiscard std::string upgrade(const std::string& peer) const
        {
            return x::testkit::exchange(this->_server.port(), "GET /ws HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                "Sec-WebSocket-Version: 13\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nCF-Connecting-IP: " + peer + "\r\n\r\n", std::chrono::milliseconds(300));
        }
};

TEST_F(LoginLimitsTest, Deadline)
{
    this->listen({.deadline = std::chrono::milliseconds(300)});
    this->open();
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_clientClosed && this->_sockets == 0;}));

    this->open();
    this->login();
    std::this_thread::sleep_for(std::chrono::milliseconds(600));
    EXPECT_TRUE(this->_client->isOpen());
    EXPECT_EQ(this->_sockets, 1);
}

TEST_F(LoginLimitsTest, PlacesOfOnePeer)
{
    this->listen({.perPeer = 1});
    this->open();

    const std::shared_ptr<x::net::WebSocket> first = this->_client;

    EXPECT_NE(this->error(this->options()), "");
    EXPECT_TRUE(this->upgrade("198.51.100.7").starts_with("HTTP/1.1 101"));
    // Admitted: its place is free, closed or not
    this->login();
    this->open();
    EXPECT_TRUE(first->isOpen());
    // Closed: free too
    this->_client->close();
    ASSERT_TRUE(x::testkit::wait_for([this] {return this->_clientClosed && this->_sockets == 1;}));
    this->open();
}

TEST_F(LoginLimitsTest, PlacesInTotal)
{
    this->listen({.total = 1});
    this->open();
    EXPECT_TRUE(this->upgrade("198.51.100.7").starts_with("HTTP/1.1 503"));
    this->login();
    EXPECT_TRUE(this->upgrade("198.51.100.7").starts_with("HTTP/1.1 101"));
}

TEST_F(LoginLimitsTest, MessageSize)
{
    this->listen({.message = 1024});
    this->open();
    this->_client->sendBinary(std::string(4096, 'b'));
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_clientClosed && this->_sockets == 0;}));
    EXPECT_EQ(this->received(), "");

    this->open();
    this->login();
    this->_client->sendBinary(std::string(100000, 'b'));
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->received().size() == 100005;}));
}
