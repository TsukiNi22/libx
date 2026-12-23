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
##  @file Grid.cpp

File Description:
##  Unit tests of Grid
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/grid/Grid.hpp>
#include <gtest/gtest.h>

/* ------------------------------- Grid ------------------------------- */

TEST(Grid, TextAndClipping)
{
    x::term::Grid grid(x::term::Size{10, 3});

    EXPECT_EQ(grid.text(0, 0, "hello", {}), 5);
    EXPECT_EQ(grid.text(8, 1, "abc", {}), 10);
    EXPECT_EQ(grid.text(0, 2, "abcdef", {}, 3), 3);
    EXPECT_EQ(grid.plain(), "hello\n        ab\nabc\n");
    grid.put(-1, 0, U'x', {});
    grid.put(0, 7, U'x', {});
    EXPECT_EQ(grid.line(0), "hello");
    EXPECT_EQ(grid.line(9), "");
    EXPECT_EQ(grid.at(99, 99).ch, U' ');
    EXPECT_TRUE(grid.row(5).empty());
}

TEST(Grid, WideCharacters)
{
    x::term::Grid grid(x::term::Size{6, 1});

    grid.put(0, 0, U'漢', {});
    EXPECT_EQ(grid.at(1, 0).ch, 0u);
    grid.put(1, 0, U'x', {});
    EXPECT_EQ(grid.line(0), " x");
    grid.put(2, 0, U'漢', {});
    grid.put(2, 0, U'a', {});
    EXPECT_EQ(grid.at(3, 0).ch, U' ');
    grid.put(5, 0, U'漢', {}); // no room for both halves
    EXPECT_EQ(grid.at(5, 0).ch, U' ');
}

TEST(Grid, CombiningMarks)
{
    x::term::Grid grid(x::term::Size{3, 1});

    grid.put(0, 0, U'e', {});
    grid.put(1, 0, U'\u0301', {});
    EXPECT_EQ(grid.at(0, 0).marks[0], U'\u0301');
    EXPECT_EQ(grid.line(0), "e\xcc\x81");
    grid.put(2, 0, U'z', {});
    grid.put(3, 0, U'\u0301', {}); // joins the last column
    EXPECT_EQ(grid.at(2, 0).marks[0], U'\u0301');
}

TEST(Grid, FillAndRestyle)
{
    x::term::Grid grid(x::term::Size{6, 2});
    const x::term::Style bold = x::term::Style{}.with(x::term::Attribute::Bold);

    grid.fill({1, 0, 3, 1}, {}, U'#');
    grid.fill({-5, 1, 99, 99}, {}, U'-');
    grid.restyle({1, 0, 2, 1}, bold);
    EXPECT_EQ(grid.plain(), " ###\n------\n");
    EXPECT_EQ(grid.at(1, 0).style, bold);
    EXPECT_EQ(grid.at(3, 0).style, x::term::Style{});
    grid.clear();
    EXPECT_EQ(grid.plain(), "\n\n");
}

TEST(Grid, Scroll)
{
    x::term::Grid grid(x::term::Size{3, 3});

    grid.text(0, 0, "a", {});
    grid.text(0, 1, "b", {});
    grid.text(0, 2, "c", {});
    grid.scroll(0, 2, 1, {});
    EXPECT_EQ(grid.plain(), "b\nc\n\n");
    grid.scroll(0, 2, -1, {});
    EXPECT_EQ(grid.plain(), "\nb\nc\n");
    grid.scroll(2, 0, 1, {}); // empty region
    EXPECT_EQ(grid.plain(), "\nb\nc\n");
    grid.scroll(0, 2, 99, {});
    EXPECT_EQ(grid.plain(), "\n\n\n");
}

TEST(Grid, InsertAndErase)
{
    x::term::Grid grid(x::term::Size{6, 1});

    grid.text(0, 0, "abcdef", {});
    grid.insert(1, 0, 2, {});
    EXPECT_EQ(grid.line(0), "a  bcd");
    grid.erase(1, 0, 2, {});
    EXPECT_EQ(grid.line(0), "abcd");
    grid.erase(1, 0, 99, {});
    EXPECT_EQ(grid.line(0), "a");
}

TEST(Grid, NoHalfOfAWideCharacterStays)
{
    x::term::Grid grid(x::term::Size{6, 1});

    grid.text(0, 0, "漢b", {});
    grid.erase(1, 0, 1, {});
    EXPECT_EQ(grid.line(0), " b");
    grid.clear();
    grid.text(0, 0, "ab漢", {});
    grid.resize({3, 1});
    EXPECT_EQ(grid.line(0), "ab");
    EXPECT_EQ(grid.at(2, 0).ch, U' ');
}

TEST(Grid, Resize)
{
    x::term::Grid grid(x::term::Size{3, 1});

    grid.text(0, 0, "abc", {});
    grid.resize({5, 2});
    EXPECT_EQ(grid.plain(), "abc\n\n");
    grid.resize({2, 1});
    EXPECT_EQ(grid.plain(), "ab\n");
    grid.resize({-1, -1});
    EXPECT_EQ(grid.size(), (x::term::Size{0, 0}));
    EXPECT_EQ(grid.plain(), "");
}

/* ------------------------------- append_cell ------------------------------- */

TEST(append_cell, RightHalfGivesNothing)
{
    std::string out;

    x::term::append_cell({0, {}, {}}, out);
    EXPECT_TRUE(out.empty());
    x::term::append_cell({U'é', {}, {}}, out);
    EXPECT_EQ(out, "é");
}
