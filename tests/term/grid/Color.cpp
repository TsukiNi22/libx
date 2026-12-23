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
##  @file Color.cpp

File Description:
##  Unit tests of Color
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/grid/Color.hpp>
#include <gtest/gtest.h>

/* ------------------------------- Color ------------------------------- */

TEST(Color, Kinds)
{
    EXPECT_TRUE(x::term::Color{}.isDefault());
    EXPECT_EQ(x::term::Color::indexed(200).kind(), x::term::ColorKind::Indexed);
    EXPECT_EQ(x::term::Color::indexed(200).value(), 200u);
    EXPECT_EQ(x::term::Color::rgb(0xFF010203).value(), 0x010203u);
    EXPECT_FALSE(x::term::Color::rgb(0).isDefault());
    EXPECT_FALSE(x::term::Color::indexed(0) == x::term::Color::rgb(0));
}

/* ------------------------------- palette ------------------------------- */

TEST(palette, CubeAndGrays)
{
    EXPECT_EQ(x::term::palette_color(16), 0x000000u);
    EXPECT_EQ(x::term::palette_color(196), 0xFF0000u);
    EXPECT_EQ(x::term::palette_color(231), 0xFFFFFFu);
    EXPECT_EQ(x::term::palette_color(232), 0x080808u);
    EXPECT_EQ(x::term::palette_color(255), 0xEEEEEEu);
}

TEST(palette, BasicColorsOfTheDesign)
{
    EXPECT_EQ(x::term::palette_color(1), 0xFF5D6Cu);
    EXPECT_EQ(x::term::palette_color(1, x::design::Scheme::Light), 0xC92A3Fu);
}

TEST(palette, ToRgb)
{
    EXPECT_EQ(x::term::to_rgb(x::term::Color{}, 0x123456), 0x123456u);
    EXPECT_EQ(x::term::to_rgb(x::term::Color::indexed(196), 0), 0xFF0000u);
    EXPECT_EQ(x::term::to_rgb(x::term::Color::rgb(0x0A0B0C), 0), 0x0A0B0Cu);
}

TEST(palette, Nearest)
{
    EXPECT_EQ(x::term::nearest_256(0xFF0000), 196);
    EXPECT_EQ(x::term::nearest_256(0x000000), 16);
    EXPECT_EQ(x::term::nearest_256(0x808080), 244);
    EXPECT_EQ(x::term::nearest_16(0xFF0000), 1);
    EXPECT_EQ(x::term::nearest_16(0x000000), 0);
    EXPECT_EQ(x::term::nearest_16(0xFFFFFF), 15);
}

/* ------------------------------- tools ------------------------------- */

TEST(blend, Ratio)
{
    EXPECT_EQ(x::term::blend(0x000000, 0xFFFFFF, 0.5), 0x808080u);
    EXPECT_EQ(x::term::blend(0x102030, 0xFFFFFF, -1.0), 0x102030u);
    EXPECT_EQ(x::term::blend(0x102030, 0x405060, 2.0), 0x405060u);
}

TEST(parse_hex, ValidAndInvalid)
{
    EXPECT_EQ(x::term::parse_hex("#0a0B0c"), 0x0A0B0Cu);
    for (const char* text: {"", "0a0b0c", "#0a0b0", "#0a0b0c0", "#0a0b0g", "#-12345"})
        EXPECT_FALSE(x::term::parse_hex(text).has_value()) << text;
}
