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
##  @file Theme.cpp

File Description:
##  Unit tests of Theme
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "../../tools/expect_code.hpp"
#include <x/term/tui/theme/Theme.hpp>
#include <x/design/colors.hpp>
#include <gtest/gtest.h>

/* ------------------------------- Theme ------------------------------- */

TEST(Theme, ColorsOfTheDesign)
{
    const x::design::Rgb bg = x::design::color(x::design::Scheme::Dark, x::design::Color::Bg);
    const x::term::Theme dark = x::term::dark_theme();

    EXPECT_EQ(x::term::to_rgb(dark.bg, 0), (static_cast<std::uint32_t>(bg.r) << 16) | (static_cast<std::uint32_t>(bg.g) << 8) | bg.b);
    EXPECT_NE(x::term::light_theme().bg, dark.bg);
}

TEST(Theme, TonesAndStyles)
{
    x::term::Theme theme = x::term::dark_theme();

    EXPECT_EQ(theme.tone(x::term::Tone::Normal), theme.text);
    EXPECT_EQ(theme.tone(x::term::Tone::Muted), theme.muted);
    EXPECT_EQ(theme.tone(x::term::Tone::Accent), theme.accent);
    EXPECT_EQ(theme.tone(x::term::Tone::Info), theme.info);
    EXPECT_EQ(theme.tone(x::term::Tone::Ok), theme.ok);
    EXPECT_EQ(theme.tone(x::term::Tone::Warn), theme.warn);
    EXPECT_EQ(theme.tone(x::term::Tone::Danger), theme.danger);
    EXPECT_EQ(theme.style().bg, theme.bg);
    EXPECT_EQ(theme.selected().bg, theme.accent_soft);
    theme.mono = true;
    EXPECT_TRUE(theme.selected().has(x::term::Attribute::Inverse));
}

/* ------------------------------- load_theme ------------------------------- */

TEST(load_theme, NamesAndAliases)
{
    const x::app::Value colors = {{"accent", "#010203"}, {"accent-soft", "default"}, {"line", "#040506"}, {"sidebar", "nonsense"}};
    const x::term::Theme theme = x::term::load_theme(colors, x::term::dark_theme());

    EXPECT_EQ(theme.accent, x::term::Color::rgb(0x010203));
    EXPECT_TRUE(theme.accent_soft.isDefault());
    EXPECT_EQ(theme.dim, x::term::Color::rgb(0x040506));
    EXPECT_EQ(x::term::load_theme(x::app::Value(), x::term::dark_theme()).bg, x::term::dark_theme().bg);
}

TEST(load_theme, WrongColors)
{
    EXPECT_CODE((void)x::term::load_theme({{"bg", "red"}}, {}), Parser);
    EXPECT_CODE((void)x::term::load_theme({{"bg", 3}}, {}), Parser);
    EXPECT_CODE((void)x::term::load_theme(x::app::Value::array({1}), {}), Parser);
}

TEST(Theme, FitsATerminalWithoutColors)
{
    x::term::Capabilities capabilities;

    EXPECT_FALSE(x::term::fit_theme(x::term::dark_theme(), capabilities).mono);
    capabilities.depth = x::term::Depth::None;

    const x::term::Theme theme = x::term::fit_theme(x::term::dark_theme(), capabilities);
    EXPECT_TRUE(theme.mono);
    EXPECT_TRUE(theme.selected().has(x::term::Attribute::Inverse));
}
