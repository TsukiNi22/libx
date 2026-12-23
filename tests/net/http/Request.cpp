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
##  @file Request.cpp

File Description:
##  Unit tests of Request
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/http/Request.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Request ------------------------------- */

_nodiscard static x::net::Parse parse(std::string text, const x::net::RequestLimits& limits = {})
{
    x::net::Request request;

    return x::net::parse_request(text, request, limits);
}

TEST(Request, Complete)
{
    std::string buffer = "POST /a%20b?x=1+2&y=%26&empty HTTP/1.1\r\nHost: h\r\nContent-Length: 4\r\nCookie: a=1\r\nCookie: b=2\r\n\r\nbodyGET /next";
    x::net::Request request;

    ASSERT_EQ(x::net::parse_request(buffer, request), x::net::Parse::Complete);
    EXPECT_EQ(request.method, "POST");
    EXPECT_EQ(request.path, "/a b");
    EXPECT_EQ(request.body, "body");
    EXPECT_EQ(request.header("host"), "h");
    EXPECT_EQ(request.header("absent"), "");
    EXPECT_EQ(request.parameter("x"), std::string("1 2"));
    EXPECT_EQ(request.parameter("y"), std::string("&"));
    EXPECT_EQ(request.parameter("empty"), std::string());
    EXPECT_FALSE(request.parameter("z").has_value());
    EXPECT_EQ(request.cookie("b"), "2");
    EXPECT_EQ(request.cookie("c"), "");
    EXPECT_EQ(buffer, "GET /next"); // the next request stays
}

TEST(Request, Incomplete)
{
    EXPECT_EQ(parse("GET / HTTP/1.1\r\nHost: h\r\n"), x::net::Parse::Incomplete);
    EXPECT_EQ(parse("POST / HTTP/1.1\r\nContent-Length: 10\r\n\r\nshort"), x::net::Parse::Incomplete);
}

TEST(Request, Invalid)
{
    for (const char* line: {"GET /../etc HTTP/1.1", "GET /%2e%2e/etc HTTP/1.1", "GET /a\\b HTTP/1.1", "GET /%00 HTTP/1.1", "GET /%zz HTTP/1.1",
        "get / HTTP/1.1", "GET / HTTP/2", "GET relative HTTP/1.1", "GET  / HTTP/1.1", "GET /"})
        EXPECT_EQ(parse(std::string(line) + "\r\n\r\n"), x::net::Parse::Invalid) << line;
    for (const char* header: {"no colon", ": empty name", "Bad Name: x", "Content-Length: x", "Content-Length: -1",
        "Content-Length: 1\r\nContent-Length: 2", "Host: a\r\nHost: b"})
        EXPECT_EQ(parse("GET / HTTP/1.1\r\n" + std::string(header) + "\r\n\r\n"), x::net::Parse::Invalid) << header;
}

TEST(Request, Limits)
{
    EXPECT_EQ(parse("GET / HTTP/1.1\r\nX: " + std::string(100, 'x'), {.header = 64, .body = 64}), x::net::Parse::HeaderLimit);
    EXPECT_EQ(parse("GET / HTTP/1.1\r\nX: " + std::string(100, 'x') + "\r\n\r\n", {.header = 64, .body = 64}), x::net::Parse::HeaderLimit);
    EXPECT_EQ(parse("POST / HTTP/1.1\r\nContent-Length: 65\r\n\r\n", {.header = 64, .body = 64}), x::net::Parse::BodyLimit);
    EXPECT_EQ(parse("POST / HTTP/1.1\r\nContent-Length: 99999999999999999999999\r\n\r\n"), x::net::Parse::BodyLimit);
    EXPECT_EQ(parse("POST / HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n"), x::net::Parse::Unsupported);
}

TEST(Request, OldVersionCloses)
{
    std::string buffer = "GET / HTTP/1.0\r\n\r\n";
    x::net::Request request;

    ASSERT_EQ(x::net::parse_request(buffer, request), x::net::Parse::Complete);
    EXPECT_EQ(request.header("connection"), "close");
}

TEST(Request, Decoding)
{
    EXPECT_EQ(x::net::percent_decode("a%2Fb"), std::string("a/b"));
    EXPECT_FALSE(x::net::percent_decode("a%2").has_value());
    EXPECT_FALSE(x::net::percent_decode("%00").has_value());
    EXPECT_EQ(x::net::cookie_value("a=1; name=va=lue;b=2", "name"), "va=lue");
    EXPECT_EQ(x::net::cookie_value("xname=1", "name"), "");
}
