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
##  @file Vt.cpp

File Description:
##  Unit tests of Vt
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/vt/Vt.hpp>
#include <gtest/gtest.h>

/* ------------------------------- Vt ------------------------------- */

TEST(Vt, PlainText)
{
    x::term::Vt vt({10, 3});

    vt.feed("hello\r\nworld");
    EXPECT_EQ(vt.text(), "hello\nworld\n\n");
    EXPECT_EQ(vt.cursor().at, (x::term::Point{5, 1}));
}

TEST(Vt, WrapWaitsForTheNextCharacter)
{
    x::term::Vt vt({5, 2});

    vt.feed("abcde");
    EXPECT_EQ(vt.cursor().at, (x::term::Point{4, 0}));
    vt.feed("f");
    EXPECT_EQ(vt.text(), "abcde\nf\n");

    x::term::Vt one({3, 1});
    one.feed("abc");
    EXPECT_EQ(one.text(), "abc\n"); // filling the screen does not scroll it
}

TEST(Vt, History)
{
    x::term::Vt vt({5, 2}, 10);

    vt.feed("1\r\n2\r\n3");
    EXPECT_EQ(vt.text(), "2\n3\n");
    ASSERT_EQ(vt.history(), 1u);
    EXPECT_EQ(vt.historyRow(0)[0].ch, U'1');
    EXPECT_TRUE(vt.historyRow(5).empty());
    vt.feed("\x1b[3J");
    EXPECT_EQ(vt.history(), 0u);

    x::term::Vt small({5, 1}, 2);
    small.feed("1\r\n2\r\n3\r\n4");
    ASSERT_EQ(small.history(), 2u);
    EXPECT_EQ(small.historyRow(0)[0].ch, U'2');
}

TEST(Vt, AlternateScreen)
{
    x::term::Vt vt({10, 2}, 5);

    vt.feed("main\x1b[?1049h");
    EXPECT_TRUE(vt.modes().alternate);
    EXPECT_EQ(vt.text(), "\n\n");
    vt.feed("\x1b[Halt\r\n\r\n\r\n");
    EXPECT_EQ(vt.history(), 0u); // the alternate screen keeps none
    vt.feed("\x1b[?1049l");
    EXPECT_EQ(vt.text(), "main\n\n");
    EXPECT_EQ(vt.cursor().at, (x::term::Point{4, 0}));
}

TEST(Vt, Resize)
{
    x::term::Vt vt({5, 3}, 5);

    vt.feed("1\r\n2\r\n3");
    vt.resize({5, 2});
    EXPECT_EQ(vt.text(), "2\n3\n");
    EXPECT_EQ(vt.cursor().at.y, 1);
    EXPECT_EQ(vt.history(), 1u);
    vt.resize({0, 0});
    EXPECT_EQ(vt.size(), (x::term::Size{1, 1}));
}

TEST(Vt, Changes)
{
    x::term::Vt vt({5, 2});
    const std::uint64_t before = vt.changes();

    vt.feed("a");
    EXPECT_GT(vt.changes(), before);
    EXPECT_GT(vt.rowChanges(0), vt.rowChanges(1));
    EXPECT_EQ(vt.rowChanges(-1), 0u);
    EXPECT_EQ(vt.rowChanges(7), 0u);
}

TEST(Vt, ResetAndRestart)
{
    x::term::Vt vt({5, 2}, 5);

    vt.feed("1\r\n2\r\n3\x1b]2;t\x07\x1b[?1h");
    vt.feed("\x1b" "c");
    EXPECT_FALSE(vt.modes().application_cursor);
    EXPECT_EQ(vt.text(), "\n\n");
    EXPECT_EQ(vt.history(), 1u);
    vt.reset();
    EXPECT_EQ(vt.history(), 0u);
    EXPECT_EQ(vt.title(), "");
}
