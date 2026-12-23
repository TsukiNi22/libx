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
##  @file Schema.cpp

File Description:
##  Unit tests of Schema
\**************************************************************/

#include "x/app/settings/Schema.hpp"
#include <gtest/gtest.h>

struct Settings {
    std::string host = "localhost";
    std::uint16_t port = 4000;
    int volume = 50;
    bool sound = true;
    std::string links = "ask";
    std::vector<std::string> peers;
};

static x::app::Schema<Settings> schema(void)
{
    x::app::Schema<Settings> result;

    result.field("host", &Settings::host)
        .field("net.port", &Settings::port, x::app::clamp<std::uint16_t>(1024, 65535))
        .field("volume", &Settings::volume, x::app::clamp(0, 100))
        .field("sound", &Settings::sound)
        .field("links", &Settings::links, x::app::one_of<std::string>({"ask", "open", "never"}))
        .field("peers", &Settings::peers);
    return result;
}

/* ------------------------------- Schema ------------------------------- */

TEST(Schema, Read)
{
    Settings settings;

    schema().read({{"host", "example"}, {"net", {{"port", 80}}}, {"volume", 1000}, {"links", "open"}, {"peers", {"a", "b"}}}, settings);
    EXPECT_EQ(settings.host, "example");
    EXPECT_EQ(settings.port, 1024);
    EXPECT_EQ(settings.volume, 100);
    EXPECT_TRUE(settings.sound);
    EXPECT_EQ(settings.links, "open");
    EXPECT_EQ(settings.peers, (std::vector<std::string>{"a", "b"}));
}

TEST(Schema, InvalidKeepsDefault)
{
    Settings settings;

    schema().read({{"host", 4}, {"net", {{"port", 70000}}}, {"sound", "yes"}, {"links", "always"}, {"peers", {1}}}, settings);
    EXPECT_EQ(settings.host, "localhost");
    EXPECT_EQ(settings.port, 4000);
    EXPECT_TRUE(settings.sound);
    EXPECT_EQ(settings.links, "ask");
    EXPECT_TRUE(settings.peers.empty());
}

TEST(Schema, WriteKeepsOtherKeys)
{
    x::app::Value values = {{"future", 1}, {"net", {{"other", 2}}}};

    schema().write(Settings{}, values);
    EXPECT_EQ(values["future"], 1);
    EXPECT_EQ(values["net"]["other"], 2);
    EXPECT_EQ(values["net"]["port"], 4000);
    EXPECT_EQ(values["links"], "ask");
}
