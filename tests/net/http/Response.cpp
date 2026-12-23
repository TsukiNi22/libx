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
##  @file Response.cpp

File Description:
##  Unit tests of Response
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/net/http/Response.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Response ------------------------------- */

TEST(Response, Serialized)
{
    const std::string text = x::net::serialize(x::net::Response::text(200, "content"), {}, false, false);

    EXPECT_TRUE(text.starts_with("HTTP/1.1 200 OK\r\n"));
    EXPECT_NE(text.find("Content-Length: 7\r\n"), std::string::npos);
    EXPECT_NE(text.find("Connection: keep-alive\r\n"), std::string::npos);
    EXPECT_NE(text.find("Content-Security-Policy: default-src 'self'"), std::string::npos);
    EXPECT_NE(text.find("X-Content-Type-Options: nosniff\r\n"), std::string::npos);
    EXPECT_TRUE(text.ends_with("\r\n\r\ncontent"));
}

TEST(Response, HeadAndHeaders)
{
    x::net::Response response = x::net::Response::text(200, "content");

    response.headers = {{"Cache-Control", "max-age=60"}, {"X-Bad", "a\r\nSet-Cookie: stolen"}, {"", "empty"}};

    const std::string text = x::net::serialize(response, {}, true, true);

    EXPECT_NE(text.find("Cache-Control: max-age=60\r\n"), std::string::npos);
    EXPECT_EQ(text.find("Cache-Control: no-store"), std::string::npos);
    EXPECT_EQ(text.find("stolen"), std::string::npos);
    EXPECT_NE(text.find("Connection: close\r\n"), std::string::npos);
    EXPECT_TRUE(text.ends_with("\r\n\r\n")); // no body for HEAD
}

TEST(Response, Factories)
{
    EXPECT_EQ(x::net::Response::json({{"a", 1}}).body, "{\"a\":1}");
    EXPECT_EQ(x::net::Response::json({}, 201).status, 201);
    EXPECT_EQ(x::net::Response::error(404).body, "Not Found\n");
    EXPECT_EQ(x::net::status_text(202), "Accepted");
    EXPECT_EQ(x::net::status_text(999), "Unknown");
}

TEST(Response, ContentTypes)
{
    EXPECT_EQ(x::net::content_type("/a/page.html"), "text/html; charset=utf-8");
    EXPECT_EQ(x::net::content_type("app.js"), "text/javascript; charset=utf-8");
    EXPECT_EQ(x::net::content_type("/A.CSS"), "text/css; charset=utf-8");
    EXPECT_EQ(x::net::content_type("/a.b/c.min.js"), "text/javascript; charset=utf-8");
    for (const std::string_view path: {"", "/", "noextension", "/a.js/file", "/file.", "/file.zzz"})
        EXPECT_EQ(x::net::content_type(path), "application/octet-stream") << path;
}
