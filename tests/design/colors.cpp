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
##  @file colors.cpp

File Description:
##  Unit tests of the colors of the design: names, terminal palette, contrast of the texts
\**************************************************************/

#include "x/design/colors.hpp"
#include <gtest/gtest.h>
#include <utility>
#include <array>

TEST(Colors, ModeNames)
{
    EXPECT_EQ(x::design::parse_mode("light"), x::design::Mode::Light);
    EXPECT_EQ(x::design::parse_mode("dark"), x::design::Mode::Dark);
    EXPECT_EQ(x::design::parse_mode("system"), x::design::Mode::Auto);
    EXPECT_EQ(x::design::parse_mode("purple"), x::design::Mode::Auto);
    for (const x::design::Mode mode: {x::design::Mode::Auto, x::design::Mode::Light, x::design::Mode::Dark})
        EXPECT_EQ(x::design::parse_mode(x::design::mode_name(mode)), mode);
}

TEST(Colors, ResolveScheme)
{
    EXPECT_EQ(x::design::resolve_scheme(x::design::Mode::Auto, true), x::design::Scheme::Dark);
    EXPECT_EQ(x::design::resolve_scheme(x::design::Mode::Auto, false), x::design::Scheme::Light);
    EXPECT_EQ(x::design::resolve_scheme(x::design::Mode::Light, true), x::design::Scheme::Light);
    EXPECT_EQ(x::design::resolve_scheme(x::design::Mode::Dark, false), x::design::Scheme::Dark);
}

TEST(Colors, FindByName)
{
    for (std::size_t i = 0; i < x::design::color_names.size(); ++i) {
        const x::design::Color name = static_cast<x::design::Color>(i);
        EXPECT_EQ(x::design::find_color(x::design::color_name(name)), name);
    }
    EXPECT_FALSE(x::design::find_color("no-such-color"));
    EXPECT_FALSE(x::design::find_color(""));
}

TEST(Colors, TerminalPalette)
{
    const x::design::Scheme dark = x::design::Scheme::Dark;
    const x::design::Rgb foreground = x::design::color(dark, x::design::Color::TerminalFg);

    EXPECT_EQ(x::design::terminal_color(dark, 16), (x::design::Rgb{0, 0, 0}));
    EXPECT_EQ(x::design::terminal_color(dark, 231), (x::design::Rgb{255, 255, 255}));
    EXPECT_EQ(x::design::terminal_color(dark, 232), (x::design::Rgb{8, 8, 8}));
    EXPECT_EQ(x::design::terminal_color(dark, 255), (x::design::Rgb{238, 238, 238}));
    EXPECT_EQ(x::design::terminal_color(dark, -1), foreground);
    EXPECT_EQ(x::design::terminal_color(dark, 256), foreground);
    EXPECT_EQ(x::design::terminal_color(dark, 1), x::design::rgb(x::design::dark_ansi[1]));
}

TEST(Colors, HexAndContrast)
{
    const x::design::Rgb black{0, 0, 0};
    const x::design::Rgb white{255, 255, 255};

    EXPECT_EQ(x::design::hex(x::design::rgb(0x0a1b2c)), "#0a1b2c");
    EXPECT_NEAR(x::design::contrast(black, white), 21.0, 0.01);
    EXPECT_NEAR(x::design::contrast(white, black), 21.0, 0.01);
    EXPECT_NEAR(x::design::contrast(white, white), 1.0, 0.01);
}

// WCAG AA: 4.5 for every text on every background it is written on
TEST(Colors, TextsAreReadable)
{
    using Color = x::design::Color;
    const std::array<std::pair<Color, Color>, 11> pairs{{
        {Color::Text, Color::Bg}, {Color::Text, Color::Surface}, {Color::Text, Color::Sidebar},
        {Color::Muted, Color::Bg}, {Color::Muted, Color::Surface}, {Color::Accent, Color::Surface},
        {Color::AccentText, Color::Accent}, {Color::DangerText, Color::Danger}, {Color::Warn, Color::WarnSoft},
        {Color::Danger, Color::DangerSoft}, {Color::TerminalFg, Color::TerminalBg},
    }};

    for (const x::design::Scheme scheme: {x::design::Scheme::Light, x::design::Scheme::Dark})
        for (const auto &[text, background]: pairs)
            EXPECT_GE(x::design::contrast(x::design::color(scheme, text), x::design::color(scheme, background)), 4.5)
                << x::design::color_name(text) << " on " << x::design::color_name(background)
                << (scheme == x::design::Scheme::Dark ? " (dark)" : " (light)");
}
