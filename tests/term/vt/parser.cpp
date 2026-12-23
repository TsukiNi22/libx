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
##  @file parser.cpp

File Description:
##  Unit tests of parser
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/vt/Vt.hpp>
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- cursor and erase ------------------------------- */

TEST(VtParser, MoveAndErase)
{
    x::term::Vt vt({10, 3});

    vt.feed("abcdef\x1b[2;3Hx");
    EXPECT_EQ(vt.screen().at(2, 1).ch, U'x');
    vt.feed("\x1b[1;3H\x1b[K");
    EXPECT_EQ(vt.screen().line(0), "ab");
    vt.feed("\x1b[2J");
    EXPECT_EQ(vt.text(), "\n\n\n");
    vt.feed("\x1b[999999999C");
    EXPECT_EQ(vt.cursor().at.x, 9);
}

TEST(VtParser, ScrollRegion)
{
    x::term::Vt vt({5, 4});

    vt.feed("a\r\nb\r\nc\r\nd\x1b[2;3r\x1b[3;1H\n");
    EXPECT_EQ(vt.text(), "a\nc\n\nd\n");
}

TEST(VtParser, LinesAndCharacters)
{
    x::term::Vt vt({5, 3});

    vt.feed("a\r\nb\r\nc\x1b[2;1H\x1b[L");
    EXPECT_EQ(vt.text(), "a\n\nb\n");
    vt.feed("\x1b[M");
    EXPECT_EQ(vt.text(), "a\nb\n\n");
    vt.feed("\x1b[1;1Habc\x1b[1G\x1b[4hX\x1b[4l");
    EXPECT_EQ(vt.screen().line(0), "Xabc");
    vt.feed("\x1b[1G\x1b[2P");
    EXPECT_EQ(vt.screen().line(0), "bc");
    vt.feed("\x1b[3;1Hx\x1b[3b");
    EXPECT_EQ(vt.screen().line(2), "xxxx");
}

/* ------------------------------- modes and reports ------------------------------- */

TEST(VtParser, Modes)
{
    x::term::Vt vt({5, 2});

    vt.feed("\x1b[?1000;1006;2004h\x1b[?25l\x1b[5 q");
    EXPECT_TRUE(vt.modes().mouse());
    EXPECT_TRUE(vt.modes().mouse_sgr);
    EXPECT_TRUE(vt.modes().bracketed_paste);
    EXPECT_FALSE(vt.cursor().visible);
    EXPECT_EQ(vt.cursor().shape, 5);
    vt.feed("\x1b[?1000l\x1b[!p");
    EXPECT_FALSE(vt.modes().mouse());
    EXPECT_TRUE(vt.cursor().visible);
}

TEST(VtParser, Replies)
{
    x::term::Vt vt({10, 3});

    vt.feed("\x1b[2;3H\x1b[6n");
    EXPECT_EQ(vt.takeReplies(), "\x1b[2;3R");
    EXPECT_EQ(vt.takeReplies(), "");
    vt.feed("\x1b[5n\x1b[c");
    EXPECT_EQ(vt.takeReplies(), "\x1b[0n\x1b[?62;22c");
}

TEST(VtParser, Title)
{
    x::term::Vt vt({5, 2});

    vt.feed("\x1b]0;my title\x07");
    EXPECT_EQ(vt.title(), "my title");
    vt.feed("\x1b]2;other\x1b\\");
    EXPECT_EQ(vt.title(), "other");
}

/* ------------------------------- broken and ignored input ------------------------------- */

TEST(VtParser, CutAnywhere)
{
    x::term::Vt vt({5, 2});

    for (const char byte: std::string("\x1b[31mé"))
        vt.feed(std::string(1, byte));
    EXPECT_EQ(vt.screen().at(0, 0).ch, U'é');
    EXPECT_EQ(vt.screen().at(0, 0).style.fg, x::term::Color::indexed(1));
}

TEST(VtParser, IgnoredAndCancelled)
{
    x::term::Vt vt({10, 2});

    vt.feed("\x1bP1$r\x1b\\A\x1b(BB\x1b[3\x18" "C\x1b[>4;2mD");
    EXPECT_EQ(vt.screen().line(0), "ABCD");
    EXPECT_EQ(vt.screen().at(3, 0).style, x::term::Style{});
}

TEST(VtParser, BrokenUtf8)
{
    x::term::Vt vt({5, 1});

    vt.feed("\xc3" "a");
    EXPECT_EQ(vt.screen().at(0, 0).ch, 0xFFFDu);
    EXPECT_EQ(vt.screen().at(1, 0).ch, U'a');
}

TEST(VtParser, EndlessSequenceDropped)
{
    x::term::Vt vt({5, 1});

    vt.feed("\x1b]0;" + std::string(70000, 'z'));
    vt.feed("\x07");
    EXPECT_EQ(vt.title(), "");
}
