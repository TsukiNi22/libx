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
##  @file replay.cpp

File Description:
##  Unit tests of replay
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/vt/Vt.hpp>
#include <gtest/gtest.h>

/* ------------------------------- replay ------------------------------- */

TEST(VtReplay, SameScreenOnAnEmptyTerminal)
{
    x::term::Vt source({12, 3});
    x::term::Vt copy({12, 3});

    source.feed("\x1b]2;title\x07\x1b[?1049h\x1b[31mred\x1b[0m\r\n漢字\x1b[?1;1000;1006h\x1b[?25l\x1b[2;2H");
    copy.feed(source.replay());
    EXPECT_EQ(copy.text(), source.text());
    EXPECT_EQ(copy.title(), "title");
    EXPECT_EQ(copy.modes().alternate, true);
    EXPECT_EQ(copy.modes().application_cursor, true);
    EXPECT_EQ(copy.modes().mouse(), true);
    EXPECT_EQ(copy.cursor(), source.cursor());
    EXPECT_EQ(copy.screen().at(0, 0).style, source.screen().at(0, 0).style);
}

TEST(VtReplay, CutSequenceIsFinished)
{
    x::term::Vt source({5, 1});
    x::term::Vt copy({5, 1});

    source.feed("a\x1b[3");
    copy.feed(source.replay());
    copy.feed("1mb");
    EXPECT_EQ(copy.screen().line(0), "ab");
    EXPECT_EQ(copy.screen().at(1, 0).style.fg, x::term::Color::indexed(1));
}
