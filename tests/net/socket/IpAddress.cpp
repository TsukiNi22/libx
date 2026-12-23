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
##  @file IpAddress.cpp

File Description:
##  Unit tests of IpAddress
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/socket/IpAddress.hpp"
#include <gtest/gtest.h>

/* ------------------------------- IpAddress ------------------------------- */

_nodiscard static x::net::IpAddress address(const std::string& text)
{
    return x::net::IpAddress::parse(text).value_or(x::net::IpAddress{});
}

TEST(IpAddress, Parse)
{
    EXPECT_EQ(address("192.168.1.5").text(), "192.168.1.5");
    EXPECT_TRUE(address("192.168.1.5").isV4());
    EXPECT_FALSE(address("fe80::1%eth0").isV4());
    EXPECT_EQ(address("fe80::1%eth0").text(), "fe80::1");
    EXPECT_TRUE(address("::ffff:10.0.0.1").isV4());
    EXPECT_EQ(address("::ffff:10.0.0.1"), address("10.0.0.1"));
}

TEST(IpAddress, Refused)
{
    for (const char* text: {"", "256.1.1.1", "1.2.3", "host.local", "1.2.3.4:80", "[::1]"})
        EXPECT_FALSE(x::net::IpAddress::parse(text).has_value()) << text;
    EXPECT_FALSE(x::net::IpAddress::parse(std::string_view("1.2.3.4\0x", 9)).has_value());
}

TEST(IpAddress, Ranges)
{
    EXPECT_TRUE(address("127.0.0.1").isLoopback());
    EXPECT_TRUE(address("::1").isLoopback());
    EXPECT_FALSE(address("10.0.0.1").isLoopback());
    for (const char* text: {"10.1.2.3", "172.16.0.1", "172.31.255.1", "192.168.0.1", "169.254.1.1", "fe80::1", "fd00::1"})
        EXPECT_TRUE(address(text).isLocal()) << text;
    for (const char* text: {"172.32.0.1", "8.8.8.8", "2001:db8::1"})
        EXPECT_FALSE(address(text).isLocal()) << text;
    EXPECT_TRUE(address("100.64.0.1").isTailnet());
    EXPECT_TRUE(address("fd7a:115c:a1e0::1").isTailnet());
    EXPECT_FALSE(address("100.128.0.1").isTailnet());
    EXPECT_TRUE(address("0.0.0.0").isAny());
    EXPECT_TRUE(address("::").isAny());
}
