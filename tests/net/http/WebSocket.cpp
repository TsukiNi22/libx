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
