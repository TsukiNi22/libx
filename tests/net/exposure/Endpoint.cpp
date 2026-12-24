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
##  @file Endpoint.cpp

File Description:
##  Unit tests of Endpoint
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/exposure/Endpoint.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Endpoint ------------------------------- */

_nodiscard static x::net::IpAddress address(const std::string& text)
{
    return x::net::IpAddress::parse(text).value_or(x::net::IpAddress{});
}

TEST(Endpoint, Names)
{
    for (const char* name: {"lan", "tailscale", "upnp", "bore", "cloudflared", "ngrok", "manual", "ssh", "relay"}) {
        ASSERT_TRUE(x::net::exposing_from(name).has_value()) << name;
        EXPECT_EQ(x::net::exposing_name(*x::net::exposing_from(name)), name);
    }
    EXPECT_FALSE(x::net::exposing_from("LAN").has_value());
}

TEST(Endpoint, Refusal)
{
    for (const x::net::Exposing mode: {x::net::Exposing::Lan, x::net::Exposing::Bore}) {
        EXPECT_EQ(x::net::refusal(mode, address("127.0.0.1")), "");
        EXPECT_EQ(x::net::refusal(mode, address("192.168.1.2")), "");
        EXPECT_NE(x::net::refusal(mode, address("203.0.113.1")), "");
        EXPECT_NE(x::net::refusal(mode, address("100.100.1.1")), "");
    }
    EXPECT_EQ(x::net::refusal(x::net::Exposing::Tailscale, address("100.100.1.1")), "");
    EXPECT_EQ(x::net::refusal(x::net::Exposing::Upnp, address("203.0.113.1")), "");
    EXPECT_EQ(x::net::refusal(x::net::Exposing::Manual, address("203.0.113.1")), "");
    EXPECT_EQ(x::net::refusal(x::net::Exposing::Relay, address("203.0.113.1")), "");
    EXPECT_NE(x::net::refusal(x::net::Exposing::Ssh, address("203.0.113.1")), ""); // the tunnel comes from loopback
}

TEST(Endpoint, Lan)
{
    x::net::Reachability state;

    state.port = 47800;
    state.lan = {{"eth0", address("192.168.1.5")}, {"wlan0", address("192.168.2.5")}};
    state.mdnsName = "pc.local";
    state.mdnsAddresses = {"192.168.1.5"};

    const std::vector<x::net::Endpoint> list = x::net::endpoints(state);

    ASSERT_EQ(list.size(), 3u);
    EXPECT_EQ(list[0].url, "https://pc.local:47800");
    EXPECT_EQ(list[0].ip, "192.168.1.5");
    EXPECT_EQ(list[1].url, "https://192.168.2.5:47800");
    EXPECT_EQ(list[2].label, "This PC");
    EXPECT_EQ(list[2].host, "127.0.0.1");
}

TEST(Endpoint, PublicFirst)
{
    x::net::Reachability state;

    state.mode = x::net::Exposing::Manual;
    state.port = 1000;
    state.publicHost = "2001:db8::1";
    state.relay = x::net::Endpoint{"relay", "", "https://relay:1", "relay", "", 1, true};

    const std::vector<x::net::Endpoint> list = x::net::endpoints(state);

    ASSERT_EQ(list.size(), 3u);
    EXPECT_EQ(list[0].label, "relay");
    EXPECT_EQ(list[1].url, "https://[2001:db8::1]:1000");
}

TEST(Endpoint, Tailnet)
{
    x::net::Reachability state;

    state.mode = x::net::Exposing::Tailscale;
    state.port = 1000;
    state.tailnet = {.up = true, .dns = "pc.tail.ts.net", .ip = "100.100.1.1", .name = "me", .https = true};
    EXPECT_EQ(x::net::endpoints(state)[0].url, "https://100.100.1.1:1000"); // no certificate: the address
    EXPECT_EQ(x::net::endpoints(state)[0].host, "pc.tail.ts.net");
    state.certificateName = "pc.tail.ts.net";
    EXPECT_EQ(x::net::endpoints(state)[0].url, "https://pc.tail.ts.net:1000");
    state.tailnet.up = false;
    EXPECT_EQ(x::net::endpoints(state).size(), 1u);
}
