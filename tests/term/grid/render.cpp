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
##  @file render.cpp

File Description:
##  Unit tests of render
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/grid/render.hpp>
#include <gtest/gtest.h>

/* ------------------------------- sgr ------------------------------- */

TEST(sgr, Attributes)
{
    x::term::Style style;

    EXPECT_EQ(x::term::sgr(style, x::term::Depth::TrueColor), "\x1b[0m");
    style.set(x::term::Attribute::Bold, true);
    style.set(x::term::Attribute::Underline, true);
    EXPECT_EQ(x::term::sgr(style, x::term::Depth::TrueColor), "\x1b[0;1;4m");
}

TEST(sgr, ColorsByDepth)
{
    const x::term::Style red{x::term::Color::rgb(0xFF0000), {}, 0};

    EXPECT_EQ(x::term::sgr(red, x::term::Depth::TrueColor), "\x1b[0;38;2;255;0;0m");
    EXPECT_EQ(x::term::sgr(red, x::term::Depth::Ansi256), "\x1b[0;38;5;196m");
    EXPECT_EQ(x::term::sgr(red, x::term::Depth::Ansi16), "\x1b[0;31m");
    EXPECT_EQ(x::term::sgr(red, x::term::Depth::None), "\x1b[0m");
}

TEST(sgr, IndexedColors)
{
    const x::term::Style basic{x::term::Color::indexed(1), x::term::Color::indexed(9), 0};
    const x::term::Style extended{x::term::Color::indexed(196), {}, 0};

    EXPECT_EQ(x::term::sgr(basic, x::term::Depth::TrueColor), "\x1b[0;31;101m");
    EXPECT_EQ(x::term::sgr(extended, x::term::Depth::Ansi256), "\x1b[0;38;5;196m");
    EXPECT_EQ(x::term::sgr(extended, x::term::Depth::Ansi16), "\x1b[0;31m");
}

/* ------------------------------- render_row ------------------------------- */

TEST(render_row, TextEndedByReset)
{
    x::term::Grid grid(x::term::Size{3, 1});

    grid.text(0, 0, "ab", {});
    EXPECT_EQ(x::term::render_row(grid, 0, x::term::Depth::TrueColor), "\x1b[0mab \x1b[0m");
}

TEST(render_row, WithoutUnicode)
{
    x::term::Grid grid(x::term::Size{4, 1});

    grid.text(0, 0, "─漢x", {});
    EXPECT_EQ(x::term::render_row(grid, 0, x::term::Depth::None, false), "\x1b[0m-? x\x1b[0m");
    EXPECT_EQ(x::term::render_row(grid, 0, x::term::Depth::None, true), "\x1b[0m─漢x\x1b[0m");
}
