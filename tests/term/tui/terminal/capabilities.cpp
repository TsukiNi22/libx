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
##  @file capabilities.cpp

File Description:
##  Unit tests of capabilities
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/tui/terminal/capabilities.hpp>
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <map>

static x::term::Capabilities parse_(const std::map<std::string, std::string, std::less<>>& variables, std::string_view overrides = {})
{
    return x::term::parse_capabilities([&variables](std::string_view name) -> std::optional<std::string> {
        const auto it = variables.find(name);

        if (it == variables.end()) return std::nullopt;
        return it->second;
    }, overrides, false);
}

/* ------------------------------- parse_capabilities ------------------------------- */

TEST(parse_capabilities, Depths)
{
    EXPECT_EQ(parse_({{"TERM", "xterm-256color"}}).depth, x::term::Depth::Ansi256);
    EXPECT_EQ(parse_({{"TERM", "xterm"}}).depth, x::term::Depth::Ansi16);
    EXPECT_EQ(parse_({{"TERM", "xterm-kitty"}}).depth, x::term::Depth::TrueColor);
    EXPECT_EQ(parse_({{"TERM", "xterm"}, {"COLORTERM", "truecolor"}}).depth, x::term::Depth::TrueColor);
    EXPECT_EQ(parse_({{"TERM", "xterm"}, {"TERM_PROGRAM", "vscode"}}).depth, x::term::Depth::TrueColor);
    EXPECT_EQ(parse_({{"TERM", "xterm-256color"}, {"NO_COLOR", "1"}}).depth, x::term::Depth::None);
}

TEST(parse_capabilities, PoorTerminals)
{
    for (const char* term: {"", "dumb", "unknown"}) {
        const x::term::Capabilities capabilities = parse_({{"TERM", term}});

        EXPECT_FALSE(capabilities.ansi) << term;
        EXPECT_FALSE(capabilities.mouse) << term;
        EXPECT_EQ(capabilities.depth, x::term::Depth::None) << term;
    }
    EXPECT_FALSE(parse_({{"TERM", "linux"}}).mouse);
    EXPECT_FALSE(parse_({{"TERM", "vt100"}}).unicode);
}

TEST(parse_capabilities, Locale)
{
    EXPECT_TRUE(parse_({{"TERM", "xterm"}, {"LANG", "fr_FR.UTF-8"}}).unicode);
    EXPECT_FALSE(parse_({{"TERM", "xterm"}, {"LANG", "C"}}).unicode);
    EXPECT_FALSE(parse_({{"TERM", "xterm"}, {"LANG", "fr_FR.UTF-8"}, {"LC_ALL", "C"}}).unicode);
}

TEST(parse_capabilities, Overrides)
{
    const x::term::Capabilities poor = parse_({{"TERM", "xterm-256color"}}, "ASCII,mono no-mouse");
    const x::term::Capabilities rich = parse_({{"TERM", "dumb"}}, "ansi truecolor mouse unicode");

    EXPECT_FALSE(poor.unicode);
    EXPECT_FALSE(poor.mouse);
    EXPECT_EQ(poor.depth, x::term::Depth::None);
    EXPECT_EQ(rich, x::term::Capabilities{});
    EXPECT_EQ(parse_({{"TERM", "xterm-kitty"}}, "16").depth, x::term::Depth::Ansi16);
    EXPECT_EQ(parse_({{"TERM", "xterm"}}, "256 nonsense").depth, x::term::Depth::Ansi256);
}

/* ------------------------------- detect_capabilities ------------------------------- */

TEST(detect_capabilities, OfTheProcess)
{
    x::testkit::Sandbox sandbox;

    sandbox.set("TERM", "xterm-256color");
    sandbox.unset("NO_COLOR");
    sandbox.set("LIBX_TEST_TTY", "16");
    EXPECT_EQ(x::term::detect_capabilities("LIBX_TEST_TTY").depth, x::term::Depth::Ansi16);
}
