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
##  @file tools.cpp

File Description:
##  Unit tests of tools
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/net/exposure/tools.hpp"
#include <gtest/gtest.h>

/* ------------------------------- tools ------------------------------- */

TEST(tools, Lines)
{
    EXPECT_EQ(x::net::tool_line(x::net::Exposing::Bore, 1000, "xtest")->args, (std::vector<std::string>{"local", "1000", "--to", "bore.pub"}));
    EXPECT_EQ(x::net::tool_line(x::net::Exposing::Upnp, 1000, "xtest")->program, "upnpc");
    EXPECT_EQ(x::net::tool_line(x::net::Exposing::Cloudflared, 1000, "xtest")->program, "cloudflared");
    EXPECT_EQ(x::net::tool_line(x::net::Exposing::Ngrok, 1000, "xtest")->program, "ngrok");
    for (const x::net::Exposing mode: {x::net::Exposing::Lan, x::net::Exposing::Tailscale, x::net::Exposing::Manual})
        EXPECT_FALSE(x::net::tool_line(mode, 1000, "xtest").has_value());
}

TEST(tools, Endpoints)
{
    const std::optional<x::net::Endpoint> bore = x::net::tool_endpoint(x::net::Exposing::Bore, "INFO listening at bore.pub:40123\n", 1000);
    const std::optional<x::net::Endpoint> ngrok = x::net::tool_endpoint(x::net::Exposing::Ngrok, "msg=started url=tcp://0.tcp.eu.ngrok.io:12345\n", 1000);
    const std::optional<x::net::Endpoint> flare = x::net::tool_endpoint(x::net::Exposing::Cloudflared, "|  https://a-b-c.trycloudflare.com  |\n", 1000);
    const std::optional<x::net::Endpoint> upnp = x::net::tool_endpoint(x::net::Exposing::Upnp, "ExternalIPAddress = 203.0.113.7\n", 1000);

    ASSERT_TRUE(bore && ngrok && flare && upnp);
    EXPECT_EQ(bore->url, "https://bore.pub:40123");
    EXPECT_TRUE(bore->endToEnd);
    EXPECT_EQ(ngrok->port, 12345);
    EXPECT_EQ(flare->host, "a-b-c.trycloudflare.com");
    EXPECT_FALSE(flare->endToEnd);
    EXPECT_EQ(upnp->url, "https://203.0.113.7:1000");
}

TEST(tools, NotThereYet)
{
    EXPECT_FALSE(x::net::tool_endpoint(x::net::Exposing::Bore, "connecting...", 1000).has_value());
    EXPECT_FALSE(x::net::tool_endpoint(x::net::Exposing::Bore, "listening at bore.pub:99999", 1000).has_value());
    EXPECT_FALSE(x::net::tool_endpoint(x::net::Exposing::Lan, "listening at bore.pub:1", 1000).has_value());
    EXPECT_EQ(x::net::tool_status(x::net::Exposing::Lan, 1), "");
    EXPECT_NE(x::net::tool_status(x::net::Exposing::Upnp, 1000).find("1000"), std::string::npos);
}

TEST(tools, Ssh)
{
    const std::string output = "debug1: Authenticating to jump.example.org:22 as 'a'\n"
        "debug1: Authenticating to 2001:db8::1:22 as 'b'\n"
        "debug1: remote forward success for: listen *:4000, connect 127.0.0.1:1000\n";
    const std::optional<x::net::Endpoint> found = x::net::tool_endpoint(x::net::Exposing::Ssh, output, 4000);

    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->host, "2001:db8::1");
    EXPECT_EQ(found->url, "https://[2001:db8::1]:4000");
    EXPECT_FALSE(x::net::tool_endpoint(x::net::Exposing::Ssh, "debug1: Authenticating to h:22 as 'a'\n", 4000).has_value()); // not opened yet
    EXPECT_FALSE(x::net::tool_line(x::net::Exposing::Ssh, 1000, "xtest").has_value());
}
