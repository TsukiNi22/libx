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
##  @file Session.cpp

File Description:
##  Unit tests of Session
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/security/checks.hpp"
#include "x/security/tls/Session.hpp"
#include <gtest/gtest.h>
#include <functional>

/* ------------------------------- Session ------------------------------- */

static void pump(x::security::Session& from, x::security::Session& to, std::string& plain)
{
    const std::string bytes = from.take();

    if (!bytes.empty()) (void)to.feed(bytes, plain);
}

class SessionTest: public ::testing::Test {
    protected:
        x::security::Context _server = x::security::Context::server(x::testkit::test_identity());
        x::security::Context _client = x::security::Context::client();
};

TEST_F(SessionTest, HandshakeAndTraffic)
{
    x::security::Session client(this->_client, "localhost");
    x::security::Session server(this->_server);
    std::string received;

    ASSERT_TRUE(x::testkit::handshake(client, server));
    EXPECT_EQ(client.peerFingerprint(), x::security::certificate_fingerprint(x::testkit::test_identity().certificate));
    EXPECT_EQ(server.serverName(), "localhost");
    EXPECT_TRUE(client.error().empty());
    if (x::security::pq_available()) EXPECT_NE(client.group().find("MLKEM"), std::string::npos);

    const std::string big(200000, 'x');

    EXPECT_TRUE(client.send(big));
    pump(client, server, received);
    EXPECT_EQ(received, big);
}

TEST_F(SessionTest, SentBeforeTheHandshake)
{
    x::security::Session client(this->_client);
    x::security::Session server(this->_server);
    std::string received;

    EXPECT_FALSE(client.established());
    EXPECT_TRUE(client.send("early"));
    for (int i = 0; i < 6; ++i) {
        pump(client, server, received);
        pump(server, client, received);
    }
    EXPECT_EQ(received, "early");
}

TEST_F(SessionTest, StrictPostQuantum)
{
    if (!x::security::pq_available()) GTEST_SKIP() << "OpenSSL 3.5 needed";

    const x::security::Context strict = x::security::Context::client(true);
    x::security::Session client(strict);
    x::security::Session server(this->_server);

    ASSERT_TRUE(x::testkit::handshake(client, server));
    EXPECT_NE(client.group().find("MLKEM"), std::string::npos);
}

TEST_F(SessionTest, NamedIdentity)
{
    x::security::CertificateOptions options;

    options.app = "xtest";
    options.names = {"named.test"};

    const x::security::Identity named = x::security::generate_identity(options);
    const std::string namedPrint = x::security::certificate_fingerprint(named.certificate);
    const std::string defaultPrint = x::security::certificate_fingerprint(x::testkit::test_identity().certificate);
    const std::function<std::string(const std::string&)> fingerprintFor = [this](const std::string& name) {
        x::security::Session client(this->_client, name);
        x::security::Session server(this->_server);

        EXPECT_TRUE(x::testkit::handshake(client, server));
        return client.peerFingerprint();
    };

    this->_server.setNamed("named.test", named);
    EXPECT_EQ(fingerprintFor("named.test"), namedPrint);
    EXPECT_EQ(fingerprintFor("NAMED.test"), namedPrint);
    EXPECT_EQ(fingerprintFor("else.test"), defaultPrint);
    this->_server.setNamed("named.test", {});
    EXPECT_EQ(fingerprintFor("named.test"), defaultPrint);
}

TEST_F(SessionTest, Garbage)
{
    x::security::Session server(this->_server);
    std::string plain;

    EXPECT_FALSE(server.feed("GET / HTTP/1.1\r\n\r\n", plain));
    EXPECT_FALSE(server.error().empty());
    EXPECT_FALSE(server.established());
    EXPECT_TRUE(plain.empty());
}

TEST_F(SessionTest, Closed)
{
    x::security::Session client(this->_client);
    x::security::Session server(this->_server);
    std::string plain;

    ASSERT_TRUE(x::testkit::handshake(client, server));
    client.close();
    EXPECT_FALSE(server.feed(client.take(), plain));
    EXPECT_TRUE(server.error().empty()); // a clean end
}
