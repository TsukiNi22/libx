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
##  @file masks.cpp

File Description:
##  Unit tests of the private masks
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/eyes/guard/masks.hpp"
#include "x/eyes/guard/host.hpp"
#include <gtest/gtest.h>

/* ------------------------------- masks ------------------------------- */

TEST(masks, Areas)
{
    const std::vector<x::desktop::WindowInfo> windows = {
        {.id = 1, .title = "Vault - KeePassXC", .app = "org.keepassxc.KeePassXC", .frame = {0, 0, 100, 50}},
        {.id = 2, .title = "notes.txt", .app = "editor", .frame = {100, 0, 80, 40}},
        {.id = 3, .title = "Vault", .app = "editor", .frame = {0, 0, 0, 0}}, // not shown
    };
    const std::vector<x::desktop::Rect> areas = x::eyes::private_areas(windows, {{.app = "*keepass*"}, {.title = "vault*"}});

    ASSERT_EQ(areas.size(), 1u);
    EXPECT_EQ(areas[0], (x::desktop::Rect{0, 0, 100, 50}));
    EXPECT_TRUE(x::eyes::private_areas(windows, {{}}).empty()); // an empty rule hides nothing
    EXPECT_TRUE(x::eyes::private_areas(windows, {{.app = "editor", .site = "example.org"}}).empty());
    EXPECT_TRUE(x::eyes::private_areas(windows, {{.app = "editor", .title = "other"}}).empty());
}

TEST(masks, Sites)
{
    const std::vector<x::eyes::PrivateRule> rules = {{.app = "firefox"}, {.site = "bank.example.org"}};

    EXPECT_TRUE(x::eyes::private_site("https://bank.example.org/x", rules));
    EXPECT_TRUE(x::eyes::private_site("https://user@www.Bank.example.org:8443", rules));
    EXPECT_FALSE(x::eyes::private_site("https://notbank.example.org/", rules));
    EXPECT_FALSE(x::eyes::private_site("https://example.org/bank.example.org", rules));
    EXPECT_FALSE(x::eyes::private_site("about:blank", rules));
}

TEST(masks, Host)
{
    EXPECT_EQ(x::eyes::url_host("http://[::1]:80/a"), "[::1]");
    EXPECT_EQ(x::eyes::url_host("https://Example.ORG./a?b=c"), "example.org");
    EXPECT_EQ(x::eyes::url_host("data:text/plain,a"), "");
    EXPECT_TRUE(x::eyes::wildcard_match("a*c?", "ABBBCD"));
    EXPECT_FALSE(x::eyes::wildcard_match("a?c", "ac"));
}
