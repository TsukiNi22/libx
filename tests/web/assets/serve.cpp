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
##  @file serve.cpp

File Description:
##  Unit tests of the answers given to an x::net server
\**************************************************************/

#include "x/web/assets/serve.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <array>

//----------------------------------------------------------------//
/* DEFINE */
static const unsigned char DATA[] = {'z', 'i', 'p'};

static const std::array<x::web::PackEntry, 1> ENTRIES{{
    {"/index.html", "text/html; charset=utf-8", "cafe", DATA, sizeof(DATA)},
}};

// The served pack: Assets can not be moved, it is filled in place
static void fill(x::web::Assets& assets)
{
    assets.add(x::web::Pack{ENTRIES});
}

static x::net::Request request(std::string method, std::string path)
{
    x::net::Request asked;

    asked.method = std::move(method);
    asked.path = std::move(path);
    return asked;
}

static bool has_header(const x::net::Response& response, std::string_view name)
{
    return std::ranges::any_of(response.headers, [name](const std::pair<std::string, std::string>& header) {return header.first == name;});
}

TEST(Serve, TypeAndHeaders)
{
    x::web::Assets assets;

    fill(assets);
    const x::net::Response response = x::web::respond(assets, request("GET", "/"));

    EXPECT_EQ(response.status, 200);
    EXPECT_EQ(response.type, "text/html; charset=utf-8");
    EXPECT_EQ(response.body, "zip");
    EXPECT_TRUE(has_header(response, "ETag"));
    EXPECT_TRUE(has_header(response, "Content-Encoding"));
    EXPECT_FALSE(has_header(response, "Content-Type")); // in its own field
}

TEST(Serve, PolicyOfTheAssetsReplacesTheOneOfTheServer)
{
    x::web::Assets assets;

    fill(assets);
    assets.setPolicy("default-src 'none'");
    const std::string wire = x::net::serialize(x::web::respond(assets, request("GET", "/")), {}, false, false);

    EXPECT_NE(wire.find("Content-Security-Policy: default-src 'none'\r\n"), std::string::npos);
    EXPECT_EQ(wire.find("Content-Security-Policy"), wire.rfind("Content-Security-Policy")); // only one
    EXPECT_EQ(wire.find("X-Content-Type-Options"), wire.rfind("X-Content-Type-Options"));
}

TEST(Serve, HeadKeepsTheBodyForItsLength)
{
    x::web::Assets assets;

    fill(assets);
    const x::net::Response response = x::web::respond(assets, request("HEAD", "/"));

    EXPECT_EQ(response.body, "zip");
    EXPECT_FALSE(has_header(response, "Content-Length"));
}

TEST(Serve, Conditional)
{
    x::web::Assets assets;

    fill(assets);
    x::net::Request asked = request("GET", "/");

    asked.headers["if-none-match"] = "\"cafe\"";
    EXPECT_EQ(x::web::respond(assets, asked).status, 304);
}
