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
##  @file client.cpp

File Description:
##  Unit tests of fetch and EventReader
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/tls/Certificate.hpp"
#include "x/testkit/security/checks.hpp"
#include "x/net/socket/Socket.hpp"
#include "x/testkit/net/fake.hpp"
#include "x/testkit/Sandbox.hpp"
#include "x/net/http/Server.hpp"
#include "x/net/http/client.hpp"
#include "x/app/paths/files.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <thread>
#include <memory>
#include <vector>

/* ------------------------------- fetch ------------------------------- */

// The request arrived with the body it announces
_nodiscard static bool whole(const std::string& request)
{
    const std::size_t end = request.find("\r\n\r\n");
    const std::size_t at = request.find("Content-Length: ");

    if (end == std::string::npos) return false;
    return at == std::string::npos || request.size() >= end + 4 + std::stoul(request.substr(at + 16));
}

// Answers one connection with these bytes once the request is whole, then closes it
class CannedAnswer {
    private:
        x::net::Socket _listener = x::net::Socket::listen("127.0.0.1", 0);
        std::string _request;
        std::thread _thread;

    public:
        _nodiscard std::string url(void) const {return "http://127.0.0.1:" + std::to_string(this->_listener.port()) + "/";};

        _nodiscard const std::string& request(void)
        {
            if (this->_thread.joinable()) this->_thread.join();
            return this->_request;
        }

        explicit CannedAnswer(std::string answer)
        {
            this->_thread = std::thread([this, answer = std::move(answer)] {
                std::optional<x::net::Socket> socket;
                x::net::Peer peer;
                std::size_t written = 0;

                if (!x::testkit::wait_for([&] {return (socket = this->_listener.accept(peer)).has_value();})) return;
                (void)x::testkit::wait_for([&] {return socket->read(this->_request) == x::net::Io::Gone || whole(this->_request);});
                (void)socket->write(answer, written);
            });
        }

        ~CannedAnswer()
        {
            if (this->_thread.joinable()) this->_thread.join();
        }
};

// The code of what fetch throws, Undefined: nothing thrown
_nodiscard static utils::exception::InternalCode thrown(const x::net::ClientRequest& request)
{
    try {
        (void)x::net::fetch(request);
    } catch (const utils::exception::IException& error) {
        return error.getCode();
    }
    return utils::exception::InternalCode::Undefined;
}

_nodiscard static x::net::ClientRequest to(const std::string& url, const std::string& method = "GET")
{
    x::net::ClientRequest request;

    request.method = method;
    request.url = url;
    request.timeout = std::chrono::seconds(5);
    return request;
}

_nodiscard static x::net::ClientResponse answered(const std::string& answer, const std::string& method = "GET")
{
    CannedAnswer server(answer);

    return x::net::fetch(to(server.url(), method));
}

TEST(fetch, LengthAndHeaders)
{
    CannedAnswer server("HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 5\r\nX-Two: a\r\nx-two:  b \r\n\r\nhellojunk");
    x::net::ClientRequest request = to(server.url() + "path?q=1#fragment");

    request.headers = {{"X-Token", "abc"}};

    const x::net::ClientResponse response = x::net::fetch(request);

    EXPECT_EQ(response.status, 200);
    EXPECT_EQ(response.body, "hello");
    EXPECT_EQ(response.header("content-type"), "text/plain");
    EXPECT_EQ(response.header("x-two"), "a, b");
    EXPECT_EQ(response.header("absent"), "");
    EXPECT_TRUE(server.request().starts_with("GET /path?q=1 HTTP/1.1\r\nHost: 127.0.0.1:"));
    EXPECT_NE(server.request().find("X-Token: abc\r\n"), std::string::npos);
    EXPECT_NE(server.request().find("Connection: close\r\n\r\n"), std::string::npos);
}

TEST(fetch, SendsItsBody)
{
    CannedAnswer server("HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n");
    x::net::ClientRequest request = to(server.url(), "POST");

    request.body = "payload";
    EXPECT_EQ(x::net::fetch(request).status, 200);
    EXPECT_NE(server.request().find("Content-Length: 7\r\n"), std::string::npos);
    EXPECT_TRUE(server.request().ends_with("\r\n\r\npayload"));
}

TEST(fetch, ChunkedAfterContinue)
{
    const x::net::ClientResponse response = answered("HTTP/1.1 100 Continue\r\n\r\nHTTP/1.1 201 Created\r\nTransfer-Encoding: chunked\r\n\r\n"
        "3\r\nabc\r\n2;x=y\r\nde\r\n0\r\nX-Trailer: 1\r\n\r\n");

    EXPECT_EQ(response.status, 201);
    EXPECT_EQ(response.body, "abcde");
}

TEST(fetch, ClosedByTheServer)
{
    EXPECT_EQ(answered("HTTP/1.0 200 OK\r\n\r\nuntil the end").body, "until the end");
}

TEST(fetch, WithoutBody)
{
    EXPECT_EQ(answered("HTTP/1.1 200 OK\r\nContent-Length: 10\r\n\r\n", "HEAD").body, "");
    EXPECT_EQ(answered("HTTP/1.1 204 No Content\r\n\r\n").status, 204);
    EXPECT_EQ(answered("HTTP/1.1 304 Not Modified\r\nContent-Length: 10\r\n\r\n").status, 304);
}

TEST(fetch, BadAnswers)
{
    const std::vector<std::pair<std::string, utils::exception::InternalCode>> answers = {
        {"SSH-2.0-server\r\n", utils::exception::InternalCode::Parser},
        {"HTTP/1.1 abc\r\n\r\n", utils::exception::InternalCode::Parser},
        {"HTTP/1.1 200 OK\r\nContent-Length: 10\r\n\r\nabc", utils::exception::InternalCode::Socket},
        {"HTTP/1.1 200 OK\r\nContent-Length: 1\r\nContent-Length: 2\r\n\r\nab", utils::exception::InternalCode::Parser},
        {"HTTP/1.1 200 OK\r\nContent-Length: 1\r\nTransfer-Encoding: chunked\r\n\r\n0\r\n\r\n", utils::exception::InternalCode::Parser},
        {"HTTP/1.1 200 OK\r\nTransfer-Encoding: gzip\r\n\r\n", utils::exception::InternalCode::Parser},
        {"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nzz\r\n", utils::exception::InternalCode::Parser},
        {"HTTP/1.1 200 OK\r\nBad header\r\n\r\n", utils::exception::InternalCode::Parser},
        {"HTTP/1.1 200", utils::exception::InternalCode::Socket},
    };

    for (const auto& [answer, code]: answers) {
        CannedAnswer server(answer);

        EXPECT_EQ(thrown(to(server.url())), code) << answer;
    }
}

TEST(fetch, Limit)
{
    for (const std::string answer: {"HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nabcde", "HTTP/1.1 200 OK\r\n\r\nabcde"}) {
        CannedAnswer server(answer);
        x::net::ClientRequest request = to(server.url());

        request.limit = 4;
        EXPECT_EQ(thrown(request), utils::exception::InternalCode::Parser) << answer;
    }
}

TEST(fetch, BodyHandedOver)
{
    CannedAnswer server("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n3\r\nabc\r\n2\r\nde\r\n0\r\n\r\n");
    x::net::ClientRequest request = to(server.url());
    std::string received;

    request.limit = 1; // not used
    request.chunk = [&received](std::string_view piece) {
        received += piece;
        return true;
    };
    EXPECT_EQ(x::net::fetch(request).body, "");
    EXPECT_EQ(received, "abcde");
}

TEST(fetch, BodyStoppedByTheCaller)
{
    CannedAnswer server("HTTP/1.1 200 OK\r\nContent-Length: 100\r\n\r\nstart");
    x::net::ClientRequest request = to(server.url());

    request.chunk = [](std::string_view) {return false;};
    EXPECT_EQ(x::net::fetch(request).status, 200);
}

TEST(fetch, NobodyAnswers)
{
    x::net::Socket silent = x::net::Socket::listen("127.0.0.1", 0); // connected by the backlog, never read
    x::net::ClientRequest request = to("http://127.0.0.1:" + std::to_string(silent.port()) + "/");

    request.timeout = std::chrono::milliseconds(200);
    EXPECT_EQ(thrown(request), utils::exception::InternalCode::Socket);
    silent.close();
    EXPECT_EQ(thrown(request), utils::exception::InternalCode::SocketInit);
}

TEST(fetch, GivenUp)
{
    x::net::Socket silent = x::net::Socket::listen("127.0.0.1", 0); // connected by the backlog, never read
    x::net::ClientRequest request = to("http://127.0.0.1:" + std::to_string(silent.port()) + "/");
    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    int asked = 0;

    request.timeout = std::chrono::seconds(60);
    request.cancelled = [&asked] {return ++asked > 3;};
    EXPECT_EQ(thrown(request), utils::exception::InternalCode::Socket);
    EXPECT_LT(std::chrono::steady_clock::now() - start, std::chrono::seconds(10));
}

TEST(fetch, RefusedRequests)
{
    const std::vector<std::string> urls = {"127.0.0.1", "ftp://127.0.0.1/", "http:///path", "http://user@127.0.0.1/", "http://127.0.0.1:0/",
        "http://127.0.0.1:99999/", "http://127.0.0.1:/", "http://[::1/", "http://[127.0.0.1]/", "http://127.0.0.1/a b",
        "http://127.0.0.1/a\r\nX-Injected: 1"};

    for (const std::string& url: urls) EXPECT_EQ(thrown(to(url)), utils::exception::InternalCode::InvalidArgument) << url;
    EXPECT_EQ(thrown(to("http://127.0.0.1/", "GET /x HTTP/1.1\r\n")), utils::exception::InternalCode::InvalidArgument);

    const std::vector<std::pair<std::string, std::string>> headers = {{"X-A", "1\r\nX-B: 2"}, {"X A", "1"}, {"Content-Length", "1"},
        {"Transfer-Encoding", "chunked"}};

    for (const std::pair<std::string, std::string>& header: headers) {
        x::net::ClientRequest request = to("http://127.0.0.1/");

        request.headers = {header};
        EXPECT_EQ(thrown(request), utils::exception::InternalCode::InvalidArgument) << header.first;
    }
}

TEST(fetch, Https)
{
    x::testkit::Sandbox sandbox;
    x::net::Loop loop;
    x::net::Server server(loop);
    x::security::CertificateOptions options;

    server.route("POST", "/echo", [](const x::net::Request& request) {return x::net::Response::text(200, request.body);});
    loop.start();
    server.listen({}, std::make_shared<x::security::Context>(x::security::Context::server(x::testkit::test_identity())));
    options.app = "libx-other";
    x::app::write_file(sandbox.path("authority.pem"), x::testkit::test_identity().certificate);
    x::app::write_file(sandbox.path("other.pem"), x::security::generate_identity(options).certificate);

    x::net::ClientRequest request = to("https://127.0.0.1:" + std::to_string(server.port()) + "/echo", "POST");

    request.body = std::string(300000, 'x');
    EXPECT_EQ(thrown(request), utils::exception::InternalCode::Encryption); // unknown to the system
    request.authority = sandbox.path("other.pem");
    EXPECT_EQ(thrown(request), utils::exception::InternalCode::Encryption);
    request.authority = sandbox.path("absent.pem");
    EXPECT_EQ(thrown(request), utils::exception::InternalCode::Read);
    request.authority = sandbox.path("authority.pem");
    EXPECT_EQ(x::net::fetch(request).body, request.body);
    request.authority.clear();
    request.pin = x::security::certificate_fingerprint(x::testkit::test_identity().certificate);
    EXPECT_EQ(x::net::fetch(request).status, 200);
    request.pin = std::string(32, 'x');
    EXPECT_EQ(thrown(request), utils::exception::InternalCode::Encryption);
}

TEST(fetch, HttpsNameOfTheHost)
{
    x::testkit::Sandbox sandbox;
    x::net::Loop loop;
    x::net::Server server(loop);
    x::net::ServerOptions options;

    options.address = "127.0.0.2"; // the certificate does not name it
    loop.start();
    server.listen(options, std::make_shared<x::security::Context>(x::security::Context::server(x::testkit::test_identity())));
    x::app::write_file(sandbox.path("authority.pem"), x::testkit::test_identity().certificate);

    x::net::ClientRequest request = to("https://127.0.0.2:" + std::to_string(server.port()) + "/");

    request.authority = sandbox.path("authority.pem");
    EXPECT_EQ(thrown(request), utils::exception::InternalCode::Encryption);
}

/* ------------------------------- EventReader ------------------------------- */

TEST(EventReader, PiecesOfAStream)
{
    x::net::EventReader reader;

    EXPECT_TRUE(reader.feed("\xEF\xBB\xBF: hello\r\nevent: a\r\ndata: 1\r").empty());

    const std::vector<x::net::ServerEvent> events = reader.feed("\ndata:2\n\nid: 7\ndata\n\nevent: nothing\n\n");

    ASSERT_EQ(events.size(), 2U);
    EXPECT_EQ(events[0].event, "a");
    EXPECT_EQ(events[0].data, "1\n2");
    EXPECT_EQ(events[0].id, "");
    EXPECT_EQ(events[1].event, "message");
    EXPECT_EQ(events[1].data, "");
    EXPECT_EQ(events[1].id, "7");
    EXPECT_EQ(reader.feed("data: kept\r\r").at(0).id, "7");
}

TEST(EventReader, Limit)
{
    x::net::EventReader line(8);
    x::net::EventReader event(8);

    EXPECT_THROW((void)line.feed("data: 123456789"), utils::exception::ErrorException);
    EXPECT_THROW((void)event.feed("data:123\ndata:456\ndata:789\n"), utils::exception::ErrorException);
}
