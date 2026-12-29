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
##  @file TlsStream.cpp

File Description:
##  Unit tests of TlsStream and TlsListener
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/tls/Certificate.hpp"
#include "x/testkit/security/checks.hpp"
#include "x/net/socket/TlsStream.hpp"
#include "x/net/socket/Socket.hpp"
#include "x/testkit/net/fake.hpp"
#include <gtest/gtest.h>
#include <thread>

/* ------------------------------- TlsStream ------------------------------- */

_nodiscard static x::security::Identity caller_identity(void)
{
    x::security::CertificateOptions options;

    options.app = "libx-caller";
    return x::security::generate_identity(options);
}

TEST(TlsStream, BothSidesShowTheirCertificate)
{
    const x::security::Identity caller = caller_identity();
    const x::security::Bytes pin = x::security::certificate_fingerprint(x::testkit::test_identity().certificate);
    const std::string large(1024 * 1024, 'x');
    x::net::TlsListener listener("127.0.0.1", 0, x::testkit::test_identity());
    std::optional<x::net::TlsStream> accepted;
    std::string error;
    std::string received;
    std::thread server([&] {accepted = listener.accept(std::chrono::seconds(5));});
    std::optional<x::net::TlsStream> stream = x::net::connect_tls("127.0.0.1", listener.port(), caller, pin, std::chrono::seconds(5), error);

    server.join();
    ASSERT_TRUE(stream.has_value()) << error;
    ASSERT_TRUE(accepted.has_value());
    EXPECT_EQ(stream->peer(), pin);
    EXPECT_EQ(accepted->peer(), x::security::certificate_fingerprint(caller.certificate));
    EXPECT_EQ(stream->address(), "127.0.0.1");
    EXPECT_EQ(accepted->address(), "127.0.0.1");
    EXPECT_TRUE(accepted->receive(received, std::chrono::milliseconds(0))); // nothing yet
    EXPECT_EQ(received, "");

    std::thread sender([&] {EXPECT_TRUE(stream->send(large, std::chrono::seconds(10)));});

    while (received.size() < large.size()) {
        const std::size_t before = received.size();

        if (!accepted->receive(received, std::chrono::seconds(5)) || received.size() == before) break;
    }
    sender.join();
    EXPECT_EQ(received, large);
    received.clear();
    EXPECT_TRUE(accepted->send("back", std::chrono::seconds(5)));
    EXPECT_TRUE(stream->receive(received, std::chrono::seconds(5)));
    EXPECT_EQ(received, "back");
    stream->close();
    EXPECT_FALSE(accepted->receive(received, std::chrono::seconds(5)));
    EXPECT_FALSE(stream->send("late", std::chrono::seconds(1)));
}

// Both write far more than the system holds, from one thread: send() on each side would stall
TEST(TlsStream, FullDuplexFromOneThread)
{
    const x::security::Bytes pin = x::security::certificate_fingerprint(x::testkit::test_identity().certificate);
    const std::string large(16 * 1024 * 1024, 'd');
    static constexpr std::size_t LIMIT = 32 * 1024 * 1024;
    x::net::TlsListener listener("127.0.0.1", 0, x::testkit::test_identity());
    std::optional<x::net::TlsStream> accepted;
    std::string error;
    std::string up;
    std::string down;
    std::thread server([&] {accepted = listener.accept(std::chrono::seconds(5));});
    std::optional<x::net::TlsStream> stream = x::net::connect_tls("127.0.0.1", listener.port(), caller_identity(), pin, std::chrono::seconds(5), error);

    server.join();
    ASSERT_TRUE(stream.has_value()) << error;
    ASSERT_TRUE(accepted.has_value());
    ASSERT_TRUE(stream->queue(large, LIMIT));
    ASSERT_TRUE(accepted->queue(large, LIMIT));
    #ifndef _WIN32 // Windows takes any size into the system at once: nothing waits in the stream there
        EXPECT_GT(stream->queued(), 0u);
        EXPECT_FALSE(stream->queue("more", 1)); // too much waits already: nothing taken
    #endif

    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);

    while ((up.size() < large.size() || down.size() < large.size()) && std::chrono::steady_clock::now() < deadline) {
        ASSERT_TRUE(accepted->receive(up, std::chrono::milliseconds(1)));
        ASSERT_TRUE(stream->receive(down, std::chrono::milliseconds(1)));
        ASSERT_NE(accepted->pump(), x::net::Io::Gone);
        ASSERT_NE(stream->pump(), x::net::Io::Gone);
    }
    EXPECT_TRUE(up == large); // not printed: too long
    EXPECT_TRUE(down == large);
    EXPECT_EQ(stream->pump(), x::net::Io::Done);
    EXPECT_EQ(stream->queued(), 0u);
}

TEST(TlsStream, UnknownServer)
{
    const x::security::Identity caller = caller_identity();
    x::net::TlsListener listener("127.0.0.1", 0, x::testkit::test_identity());
    std::optional<x::net::TlsStream> accepted;
    std::string error;
    std::thread server([&] {accepted = listener.accept(std::chrono::seconds(5));});

    EXPECT_FALSE(x::net::connect_tls("127.0.0.1", listener.port(), caller, std::string(32, 'x'), std::chrono::seconds(5), error).has_value());
    server.join();
    EXPECT_NE(error, "");
    EXPECT_FALSE(accepted.has_value());
}

TEST(TlsStream, CallerWithoutCertificate)
{
    x::net::TlsListener listener("127.0.0.1", 0, x::testkit::test_identity());
    std::optional<x::net::TlsStream> accepted;
    std::thread server([&] {accepted = listener.accept(std::chrono::seconds(5));});

    (void)x::testkit::tls_exchange(listener.port(), "hello", std::chrono::seconds(2));
    server.join();
    EXPECT_FALSE(accepted.has_value());
}

TEST(TlsStream, NobodyThere)
{
    const x::security::Identity caller = caller_identity();
    x::net::Socket unused = x::net::Socket::listen("127.0.0.1", 0);
    const std::uint16_t port = unused.port();
    x::net::TlsListener listener("127.0.0.1", 0, x::testkit::test_identity());
    std::string error;

    unused.close();
    EXPECT_FALSE(listener.accept(std::chrono::milliseconds(50)).has_value());
    EXPECT_FALSE(x::net::connect_tls("127.0.0.1", port, caller, std::string(32, 'x'), std::chrono::seconds(1), error).has_value());
    EXPECT_NE(error, "");
}
