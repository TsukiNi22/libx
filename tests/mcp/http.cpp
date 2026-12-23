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
##  @file http.cpp

File Description:
##  Unit tests of http
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/mcp/http.hpp"
#include <gtest/gtest.h>

/* ------------------------------- http_handler ------------------------------- */

_nodiscard static x::net::Request post(const std::string& authorization, const std::string& body, const std::string& origin = "")
{
    x::net::Request request;

    request.method = "POST";
    request.path = "/mcp";
    request.body = body;
    if (!authorization.empty()) request.headers["authorization"] = authorization;
    if (!origin.empty()) request.headers["origin"] = origin;
    return request;
}

class HttpHandlerTest: public ::testing::Test {
    protected:
        static constexpr const char* ping = R"({"jsonrpc":"2.0","id":1,"method":"ping"})";

        x::mcp::Registry _registry;
        x::mcp::Server _server{{.name = "test", .version = "1.0"}, this->_registry};
        x::net::Handler _handler = x::mcp::http_handler(this->_server, "secret-token");
};

TEST_F(HttpHandlerTest, Answered)
{
    const x::net::Response response = this->_handler(post("Bearer secret-token", ping));

    EXPECT_EQ(response.status, 200);
    EXPECT_NE(response.body.find("\"id\":1"), std::string::npos);
    EXPECT_EQ(this->_handler(post("Bearer secret-token", R"({"jsonrpc":"2.0","method":"notifications/initialized"})")).status, 202);
}

TEST_F(HttpHandlerTest, Authorization)
{
    for (const char* authorization: {"", "secret-token", "Bearer ", "Bearer wrong", "Bearer secret-token-more", "Basic secret-token"})
        EXPECT_EQ(this->_handler(post(authorization, ping)).status, 401) << authorization;
    EXPECT_EQ(x::mcp::http_handler(this->_server, "")(post("Bearer ", ping)).status, 401);
}

TEST_F(HttpHandlerTest, Origin)
{
    for (const char* origin: {"http://localhost", "https://127.0.0.1:8080", "http://[::1]:1"})
        EXPECT_EQ(this->_handler(post("Bearer secret-token", ping, origin)).status, 200) << origin;
    for (const char* origin: {"null", "http://evil.test", "http://localhost.evil.test", "http://127.0.0.1:x", "ftp://localhost"})
        EXPECT_EQ(this->_handler(post("Bearer secret-token", ping, origin)).status, 403) << origin;
}

TEST_F(HttpHandlerTest, BadJson)
{
    const x::net::Response response = this->_handler(post("Bearer secret-token", "{"));

    EXPECT_EQ(response.status, 400);
    EXPECT_NE(response.body.find("-32700"), std::string::npos);
}
