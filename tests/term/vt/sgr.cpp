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
##  @file sgr.cpp

File Description:
##  Unit tests of sgr
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/vt/Vt.hpp>
#include <gtest/gtest.h>

/* ------------------------------- SGR ------------------------------- */

TEST(VtSgr, BasicColorsAndAttributes)
{
    x::term::Vt vt({10, 1});

    vt.feed("\x1b[1;31;102mA\x1b[0mB\x1b[97;3mC\x1b[23;39mD");
    EXPECT_EQ(vt.screen().at(0, 0).style.fg, x::term::Color::indexed(1));
    EXPECT_EQ(vt.screen().at(0, 0).style.bg, x::term::Color::indexed(10));
    EXPECT_TRUE(vt.screen().at(0, 0).style.has(x::term::Attribute::Bold));
    EXPECT_EQ(vt.screen().at(1, 0).style, x::term::Style{});
    EXPECT_EQ(vt.screen().at(2, 0).style.fg, x::term::Color::indexed(15));
    EXPECT_EQ(vt.screen().at(3, 0).style, x::term::Style{});
}

TEST(VtSgr, ExtendedColors)
{
    x::term::Vt vt({10, 1});

    vt.feed("\x1b[38;5;200mA\x1b[38;2;1;2;3mB\x1b[48:2::4:5:6mC\x1b[0;38;5;1;1mD\x1b[0;38:5:7mE");
    EXPECT_EQ(vt.screen().at(0, 0).style.fg, x::term::Color::indexed(200));
    EXPECT_EQ(vt.screen().at(1, 0).style.fg, x::term::Color::rgb(0x010203));
    EXPECT_EQ(vt.screen().at(2, 0).style.bg, x::term::Color::rgb(0x040506));
    EXPECT_EQ(vt.screen().at(3, 0).style.fg, x::term::Color::indexed(1));
    EXPECT_TRUE(vt.screen().at(3, 0).style.has(x::term::Attribute::Bold));
    EXPECT_EQ(vt.screen().at(4, 0).style.fg, x::term::Color::indexed(7));
}

TEST(VtSgr, UnderlineStylesAndBrokenColor)
{
    x::term::Vt vt({10, 1});

    vt.feed("\x1b[4:3mA\x1b[4:0mB\x1b[38mC\x1b[38;5mD");
    EXPECT_TRUE(vt.screen().at(0, 0).style.has(x::term::Attribute::Underline));
    EXPECT_FALSE(vt.screen().at(1, 0).style.has(x::term::Attribute::Underline));
    EXPECT_TRUE(vt.screen().at(2, 0).style.fg.isDefault());
    EXPECT_TRUE(vt.screen().at(3, 0).style.fg.isDefault());
}
