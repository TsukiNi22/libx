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
##  @file feed.cpp

File Description:
##  Unit tests of the signed release feed
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/settings/access.hpp"
#include "x/suite/update/feed.hpp"
#include "x/testkit/fuzz.hpp"
#include <gtest/gtest.h>

static const std::string DIGEST(64, 'a');

static x::app::Value sample(void)
{
    return {{"format", 1}, {"generated", 1766500000U}, {"expires", 1798036000U}, {"sequence", 7U}, {"apps", {
        {{"name", "xmouse"}, {"version", "1.0.17"}, {"notes", "Fixes\n\tand more"}, {"assets", {
            {{"name", "xmouse.apk"}, {"url", "https://example.org/xmouse.apk"}, {"sha256", DIGEST}, {"size", 42U}},
        }}},
        {{"name", "xdesk"}, {"version", "2.0.0"}},
    }}};
}

static void expect_refused(const std::string& text)
{
    try {
        (void)x::suite::read_feed(text);
        FAIL() << "Accepted: " << text;
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::Parser);
    }
}

/* ------------------------------- Feed ------------------------------- */

TEST(Feed, Read)
{
    const x::suite::Feed feed = x::suite::read_feed(sample().dump());

    EXPECT_EQ(feed.generated, 1766500000);
    ASSERT_EQ(feed.apps.size(), 2U);
    EXPECT_EQ(feed.apps[0].notes, "Fixes\n\tand more");
    ASSERT_EQ(feed.apps[0].assets.size(), 1U);
    EXPECT_EQ(feed.apps[0].assets[0].size, 42U);
    EXPECT_TRUE(feed.apps[1].assets.empty());
}

TEST(Feed, RefusesInvalidContent)
{
    expect_refused("");
    expect_refused("[]");
    expect_refused("{");

    const std::vector<std::pair<std::string, x::app::Value>> changes = {
        {"/format", 2}, {"/generated", "now"}, {"/apps", 3}, {"/apps/0", "xmouse"}, {"/apps/0/name", "../xmouse"},
        {"/apps/0/version", "latest"}, {"/apps/0/version", "1.0 ; reboot"}, {"/apps/0/notes", "\x1b[2J"}, // xstyle: ignore LU-ANSI (hostile input of the test)
        {"/apps/0/assets/0/name", "a/b"}, {"/apps/0/assets/0/url", "http://example.org/a"},
        {"/apps/0/assets/0/url", "https://example.org/a b"}, {"/apps/0/assets/0/sha256", "abcd"},
        {"/expires", "never"}, {"/expires", 1U}, {"/sequence", -1},
        {"/apps/0/assets/0/size", 0U}, {"/apps/0/assets/0/size", -1}, {"/apps/0/assets/0/size", 5000000000ULL},
    };

    for (const auto &[path, value]: changes) {
        x::app::Value feed = sample();
        feed[x::app::Value::json_pointer(path)] = value;
        expect_refused(feed.dump());
    }
}

TEST(Feed, ReadRelease)
{
    x::app::Value entry = sample()["apps"][0];

    entry["extra"] = true; // unknown members are ignored
    const x::suite::Release release = x::suite::read_release(entry);
    EXPECT_EQ(release.name, sample()["apps"][0]["name"].get<std::string>());
    EXPECT_EQ(release.version, sample()["apps"][0]["version"].get<std::string>());
    entry["name"] = "../evil";
    EXPECT_THROW((void)x::suite::read_release(entry), utils::exception::IException);
    EXPECT_THROW((void)x::suite::read_release(x::app::Value::array()), utils::exception::IException);
}

TEST(Feed, FindUpdate)
{
    const x::suite::Feed feed = x::suite::read_feed(sample().dump());

    EXPECT_EQ(x::suite::find_update(feed, "xmouse", "1.0.9").value().version, "1.0.17");
    EXPECT_FALSE(x::suite::find_update(feed, "xmouse", "1.0.17").has_value());
    EXPECT_FALSE(x::suite::find_update(feed, "xmouse", "1.1.0").has_value()); // never back
    EXPECT_FALSE(x::suite::find_update(feed, "xtty", "0.1.0").has_value());
}

TEST(Feed, FindOffers)
{
    const std::vector<x::suite::Status> statuses = {
        {"xmouse", "1.0.0", false, x::suite::ServiceState::None},
        {"xdesk", "2.0.0", true, x::suite::ServiceState::Active},
        {"xnote", std::nullopt, false, x::suite::ServiceState::None},
    };
    const std::vector<x::suite::Offer> offers = x::suite::find_offers(x::suite::read_feed(sample().dump()), statuses);

    ASSERT_EQ(offers.size(), 1U);
    EXPECT_EQ(offers[0].installed, "1.0.0");
    EXPECT_EQ(offers[0].release.name, "xmouse");
}

TEST(Feed, Fuzz)
{
    x::testkit::fuzz({sample().dump()}, 500, [](const std::string& input) {
        try {
            (void)x::suite::read_feed(input);
        } catch (const utils::exception::IException&) { /* refused */ }
    });
}
