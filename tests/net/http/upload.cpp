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
##  @file upload.cpp

File Description:
##  Unit tests of the uploads of Server
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/net/socket/Socket.hpp"
#include "x/testkit/net/fake.hpp"
#include "x/net/http/Server.hpp"
#include <gtest/gtest.h>
#include <atomic>
#include <mutex>

/* ------------------------------- Server::routeUpload ------------------------------- */

class UploadTest: public ::testing::Test {
    protected:
        std::mutex _lock;
        std::string _body; // of every upload
        std::atomic<int> _asked = 0;
        std::atomic<int> _aborted = 0;
        x::net::Loop _loop;
        x::net::Server _server{this->_loop};

        _nodiscard std::string body(void)
        {
            const std::lock_guard held(this->_lock);

            return this->_body;
        }

        // The answer to a POST /up with these headers and this body
        _nodiscard std::string post(const std::string& headers, const std::string& body, const std::string& target = "/up") {return x::testkit::exchange(this->_server.port(), "POST " + target + " HTTP/1.1\r\nConnection: close\r\n" + headers + "\r\n" + body);};

        void SetUp(void) override
        {
            x::net::ServerOptions options;

            options.requestTimeout = std::chrono::milliseconds(500);
            this->_server.routeUpload("POST", "/up", [this](const x::net::Request& request) -> std::variant<x::net::Upload, x::net::Response> {
                x::net::Upload upload;

                ++this->_asked;
                if (request.query == "refuse") return x::net::Response::error(403);
                upload.data = [this](std::string_view piece) {
                    const std::lock_guard held(this->_lock);

                    this->_body.append(piece);
                    return piece.find('!') == std::string_view::npos;
                };
                upload.done = [this](x::net::Reply reply) {reply(x::net::Response::text(200, this->body()));};
                upload.aborted = [this] {++this->_aborted;};
                return upload;
            }, 64);
            this->_loop.start();
            this->_server.listen(options);
        }
};

TEST_F(UploadTest, WithALength)
{
    const std::string answer = this->post("Content-Length: 5\r\n", "hello");

    EXPECT_TRUE(answer.starts_with("HTTP/1.1 200 "));
    EXPECT_TRUE(answer.ends_with("hello"));
    EXPECT_EQ(this->_aborted, 0);
}

TEST_F(UploadTest, Chunked)
{
    EXPECT_TRUE(this->post("Transfer-Encoding: chunked\r\n", "3\r\nabc\r\n2\r\nde\r\n0\r\n\r\n").ends_with("abcde"));
}

TEST_F(UploadTest, Empty)
{
    EXPECT_TRUE(this->post("Content-Length: 0\r\n", "").starts_with("HTTP/1.1 200 "));
}

TEST_F(UploadTest, TwoOnOneConnection)
{
    const std::string answers = x::testkit::exchange(this->_server.port(),
        "POST /up HTTP/1.1\r\nContent-Length: 3\r\n\r\nonePOST /up HTTP/1.1\r\nContent-Length: 3\r\nConnection: close\r\n\r\ntwo");

    EXPECT_TRUE(answers.ends_with("onetwo"));
    EXPECT_EQ(this->_asked, 2);
}

TEST_F(UploadTest, ContinueAnswered)
{
    const std::string answer = this->post("Content-Length: 2\r\nExpect: 100-continue\r\n", "ok");

    EXPECT_TRUE(answer.starts_with("HTTP/1.1 100 Continue\r\n\r\nHTTP/1.1 200 "));
}

TEST_F(UploadTest, RefusedBeforeTheHandler)
{
    EXPECT_TRUE(this->post("Content-Length: 65\r\n", "").starts_with("HTTP/1.1 413 "));
    EXPECT_TRUE(this->post("Content-Length: 99999999999999999999999\r\n", "").starts_with("HTTP/1.1 413 "));
    EXPECT_TRUE(this->post("Content-Length: 3\r\nTransfer-Encoding: chunked\r\n", "0\r\n\r\n").starts_with("HTTP/1.1 400 "));
    EXPECT_TRUE(this->post("Transfer-Encoding: gzip, chunked\r\n", "").starts_with("HTTP/1.1 501 "));
    EXPECT_TRUE(this->post("Content-Length: -1\r\n", "").starts_with("HTTP/1.1 400 "));
    EXPECT_EQ(this->_asked, 0);
}

TEST_F(UploadTest, RefusedByTheHandler)
{
    EXPECT_TRUE(this->post("Content-Length: 5\r\n", "hello", "/up?refuse").starts_with("HTTP/1.1 403 "));
    EXPECT_TRUE(this->post("Content-Length: 2\r\n", "a!").starts_with("HTTP/1.1 400 "));
    EXPECT_EQ(this->_aborted, 0);
}

TEST_F(UploadTest, AbortedPastTheLimit)
{
    EXPECT_TRUE(this->post("Transfer-Encoding: chunked\r\n", "41\r\n" + std::string(65, 'x') + "\r\n0\r\n\r\n").starts_with("HTTP/1.1 413 "));
    EXPECT_EQ(this->_aborted, 1);
    EXPECT_TRUE(this->post("Transfer-Encoding: chunked\r\n", "zz\r\n").starts_with("HTTP/1.1 400 "));
    EXPECT_EQ(this->_aborted, 2);
}

TEST_F(UploadTest, AbortedWhenTooSlow)
{
    (void)this->post("Content-Length: 10\r\n", "abc");
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_aborted == 1;}));
}

TEST_F(UploadTest, AbortedWhenTheClientLeaves)
{
    x::net::Socket client = x::net::Socket::connect("127.0.0.1", this->_server.port(), std::chrono::seconds(5));
    std::size_t written = 0;

    EXPECT_EQ(client.write("POST /up HTTP/1.1\r\nContent-Length: 10\r\n\r\nabc", written), x::net::Io::Done);
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->body() == "abc";}));
    client.close();
    EXPECT_TRUE(x::testkit::wait_for([this] {return this->_aborted == 1;}));
}

TEST(upload, FilteredAddress)
{
    std::atomic<int> asked = 0;
    x::net::Loop loop;
    x::net::Server server(loop);

    server.filter([](const x::net::IpAddress&) {return false;});
    server.routeUpload("POST", "/up", [&asked](const x::net::Request&) -> std::variant<x::net::Upload, x::net::Response> {
        ++asked;
        return x::net::Response::error(403);
    }, 64);
    loop.start();
    server.listen({});
    EXPECT_EQ(x::testkit::exchange(server.port(), "POST /up HTTP/1.1\r\nContent-Length: 2\r\n\r\nok"), "");
    EXPECT_EQ(asked, 0);
}
