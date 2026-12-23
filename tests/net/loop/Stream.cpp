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
##  @file Stream.cpp

File Description:
##  Unit tests of Stream
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/security/checks.hpp"
#include "x/testkit/net/fake.hpp"
#include "x/net/loop/Stream.hpp"
#include <gtest/gtest.h>
#include <atomic>
#include <mutex>

/* ------------------------------- Stream ------------------------------- */

struct Link {
    x::net::Socket listener = x::net::Socket::listen("127.0.0.1", 0);
    x::net::Socket client = x::net::Socket::connect("127.0.0.1", listener.port(), std::chrono::seconds(5));
    x::net::Socket server;
    x::net::Peer peer;

    Link(void)
    {
        std::optional<x::net::Socket> accepted;

        EXPECT_TRUE(x::testkit::wait_for([&] {
            accepted = this->listener.accept(this->peer);
            return accepted.has_value();
        }));
        if (accepted) this->server = std::move(*accepted);
    }
};

TEST(Stream, EchoAndClose)
{
    Link link;
    x::net::Loop loop;
    const std::shared_ptr<x::net::Stream> stream = std::make_shared<x::net::Stream>(loop, std::move(link.server), std::nullopt, link.peer);
    std::atomic<bool> closed = false;
    std::string answer;
    std::size_t written = 0;

    stream->onData([raw = stream.get()](std::string_view data) {raw->send(std::string(data));});
    stream->onClose([&closed](const std::string& error) {closed = error.empty();});
    stream->start();
    loop.start();
    (void)link.client.write("ping", written);
    EXPECT_TRUE(x::testkit::wait_for([&] {
        (void)link.client.read(answer);
        return answer == "ping";
    }));
    stream->send("pushed"); // from another thread
    stream->close();
    EXPECT_TRUE(x::testkit::wait_for([&] {return link.client.read(answer) == x::net::Io::Gone;}));
    EXPECT_EQ(answer, "pingpushed");
    EXPECT_TRUE(x::testkit::wait_for([&closed] {return closed.load();}));
    EXPECT_TRUE(stream->peer().address.isLoopback());
    stream->send("late"); // closed: ignored
}

TEST(Stream, OverTls)
{
    Link link;
    const x::security::Context serverContext = x::security::Context::server(x::testkit::test_identity());
    const x::security::Context clientContext = x::security::Context::client();
    x::net::Loop loop;
    const std::shared_ptr<x::net::Stream> server = std::make_shared<x::net::Stream>(loop, std::move(link.server), std::optional<x::security::Session>(std::in_place, serverContext), link.peer);
    const std::shared_ptr<x::net::Stream> client = std::make_shared<x::net::Stream>(loop, std::move(link.client), std::optional<x::security::Session>(std::in_place, clientContext), link.peer);
    std::atomic<bool> answered = false;
    std::string answer;

    server->onData([raw = server.get()](std::string_view data) {raw->send("echo " + std::string(data));});
    client->onOpen([raw = client.get()] {raw->send("secret");});
    client->onData([&](std::string_view data) {
        answer.append(data);
        if (answer == "echo secret") answered = true;
    });
    server->start();
    client->start();
    loop.start();
    EXPECT_TRUE(x::testkit::wait_for([&answered] {return answered.load();}));
    loop.stop();
    EXPECT_TRUE(client->tls()->established());
}

TEST(Stream, ReleasedWithTheLoop)
{
    Link link;
    const std::shared_ptr<int> token = std::make_shared<int>(0);
    std::weak_ptr<x::net::Stream> weak;

    {
        x::net::Loop loop;
        const std::shared_ptr<x::net::Stream> stream = std::make_shared<x::net::Stream>(loop, std::move(link.server), std::nullopt, link.peer);

        // A callback holding its own stream: the cycle ends with the loop
        stream->onData([stream, token](std::string_view) {});
        stream->start();
        weak = stream;
    }
    EXPECT_TRUE(weak.expired());
    EXPECT_EQ(token.use_count(), 1);
}
