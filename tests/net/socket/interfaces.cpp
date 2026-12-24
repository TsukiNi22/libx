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
##  @file interfaces.cpp

File Description:
##  Unit tests of interfaces
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/socket/interfaces.hpp"
#include <gtest/gtest.h>
#include <algorithm>

/* ------------------------------- interfaces ------------------------------- */

_nodiscard static x::net::Interface entry(const std::string& name, const std::string& address)
{
    return {name, x::net::IpAddress::parse(address).value_or(x::net::IpAddress{})};
}

TEST(interfaces, Machine)
{
    const std::vector<x::net::Interface> all = x::net::interfaces();

    #ifdef _WIN32
        if (all.empty()) GTEST_SKIP() << "no adapter listed, as wine does in a container";
    #endif
    EXPECT_TRUE(std::any_of(all.begin(), all.end(), [](const x::net::Interface& interface) {return interface.address.isLoopback();}));
}

TEST(interfaces, LanOnly)
{
    const std::vector<x::net::Interface> all = {
        entry("lo", "127.0.0.1"), entry("docker0", "172.17.0.1"), entry("br-1234", "172.18.0.1"), entry("veth9", "10.0.0.9"),
        entry("virbr0", "192.168.122.1"), entry("tailscale0", "100.100.1.2"), entry("wlan0", "fe80::1"), entry("eth0", "192.168.1.5"),
    };
    const std::vector<x::net::Interface> lan = x::net::lan_interfaces(all);

    ASSERT_EQ(lan.size(), 1u);
    EXPECT_EQ(lan[0].name, "eth0");
    EXPECT_TRUE(x::net::lan_interfaces({}).empty());
}

TEST(interfaces, Tailscale)
{
    EXPECT_EQ(x::net::tailscale_address({entry("eth0", "100.70.0.1"), entry("Tailscale", "100.100.1.2")})->text(), "100.100.1.2");
    EXPECT_FALSE(x::net::tailscale_address({entry("eth0", "100.70.0.1")}).has_value());

    // macOS: the tunnel of tailscale is one utunN among others
    EXPECT_EQ(x::net::tailscale_address({entry("utun0", "10.8.0.2"), entry("utun4", "100.101.0.3")})->text(), "100.101.0.3");
    EXPECT_FALSE(x::net::tailscale_address({entry("utun0", "10.8.0.2")}).has_value());
}
