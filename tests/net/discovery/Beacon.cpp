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
##  @file Beacon.cpp

File Description:
##  Unit tests of Beacon
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/discovery/Beacon.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Beacon ------------------------------- */

_nodiscard static x::net::Announce announce(void)
{
    x::net::Announce announce;

    announce.app = "xtest";
    announce.version = 2;
    announce.name = "desk";
    announce.port = 47800;
    announce.fingerprint = "ABCD";
    announce.extra = {{"os", "linux"}};
    return announce;
}

TEST(Beacon, ANameCannotDriveTheTerminal)
{
    const std::string data = R"({"xtest":2,"name":"de\u001b[2Jsk\r\n","port":47800})"; // xstyle: ignore LU-ANSI - test data: what a hostile sender puts in a name
    const std::optional<x::net::Discovered> found = x::net::parse_announcement("xtest", 2, data, "192.168.1.2");

    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->name, "de[2Jsk");
}

TEST(Beacon, Announcement)
{
    const std::string data = x::net::announcement(announce());
    const std::optional<x::net::Discovered> found = x::net::parse_announcement("xtest", 2, data, "192.168.1.2");

    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->name, "desk");
    EXPECT_EQ(found->host, "192.168.1.2");
    EXPECT_EQ(found->port, 47800);
    EXPECT_EQ(found->fingerprint, "ABCD");
    EXPECT_EQ(found->extra["os"], "linux");
}

TEST(Beacon, Ignored)
{
    const std::string data = x::net::announcement(announce());

    EXPECT_FALSE(x::net::parse_announcement("other", 2, data, "h").has_value());
    EXPECT_FALSE(x::net::parse_announcement("xtest", 1, data, "h").has_value());
    for (const char* broken: {"", "{", "[1]", R"({"xtest":2})", R"({"xtest":2,"port":0})", R"({"xtest":2,"port":70000})", R"({"xtest":"2","port":1})"})
        EXPECT_FALSE(x::net::parse_announcement("xtest", 2, broken, "h").has_value()) << broken;
    EXPECT_FALSE(x::net::parse_announcement("xtest", 2, R"({"xtest":2,"port":1,"x":")" + std::string(3000, 'x') + "\"}", "h").has_value());
}

TEST(Beacon, SentAndScanned)
{
    const std::uint16_t port = x::net::Socket::udp("127.0.0.1", 0).port(); // free a moment ago
    x::net::Loop loop;
    x::net::Beacon beacon(loop);

    loop.start();
    beacon.start(announce(), port, std::chrono::milliseconds(50), "127.0.0.1");

    const std::vector<x::net::Discovered> found = x::net::scan("xtest", 2, port, std::chrono::milliseconds(500));

    beacon.stop();
    beacon.stop();
    ASSERT_EQ(found.size(), 1u); // once per host and port
    EXPECT_EQ(found[0].host, "127.0.0.1");
}

TEST(Beacon, BadTarget)
{
    x::net::Loop loop;
    x::net::Beacon beacon(loop);

    try {
        beacon.start(announce(), 1, std::chrono::seconds(1), "not an address");
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::InvalidArgument);
    }
}
