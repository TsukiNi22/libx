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
##  @file frame.cpp

File Description:
##  Unit tests of frame
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/tui/widget/frame.hpp>
#include <gtest/gtest.h>
#include <string>
#include <vector>

static bool has_(const x::term::Grid& grid, const int row, const std::string& text)
{
    return grid.line(row).find(text) != std::string::npos;
}

/* ------------------------------- draw_frame ------------------------------- */

TEST(draw_frame, TitleNoteAndInside)
{
    x::term::Grid grid(x::term::Size{30, 4});
    const x::term::Theme theme = x::term::dark_theme();
    const x::term::Rect inside = x::term::draw_frame(grid, {0, 0, 30, 4}, "Title", theme, x::term::Border::Rounded, "note");

    EXPECT_EQ(inside, (x::term::Rect{2, 1, 26, 2}));
    EXPECT_TRUE(has_(grid, 0, "╭─ Title ─"));
    EXPECT_TRUE(has_(grid, 0, " note ─╮"));
    EXPECT_TRUE(has_(grid, 3, "╰──"));
}

TEST(draw_frame, BordersAndSmallAreas)
{
    x::term::Grid grid(x::term::Size{6, 3});
    const x::term::Theme theme = x::term::dark_theme();

    (void)x::term::draw_frame(grid, {0, 0, 6, 3}, "", theme, x::term::Border::Ascii);
    EXPECT_EQ(grid.line(0), "+----+");
    EXPECT_EQ(grid.line(1), "|    |");
    EXPECT_TRUE(x::term::draw_frame(grid, {0, 0, 1, 1}, "t", theme).empty());
}

/* ------------------------------- draw_hints ------------------------------- */

TEST(draw_hints, TextAndClicks)
{
    x::term::Grid grid(x::term::Size{20, 1});
    x::term::Hits hits;
    int quits = 0;
    const std::vector<x::term::Hint> hints = {{"enter", "open", {}}, {"ctrl+x", "far too long to fit", {}}, {"q", "quit", [&quits] {++quits;}}};

    x::term::draw_hints(grid, {0, 0, 20, 1}, hints, x::term::dark_theme(), &hits);
    EXPECT_EQ(grid.line(0), "enter open  q quit");
    EXPECT_TRUE(hits.handle(x::term::Mouse{x::term::MouseButton::Left, x::term::MouseAction::Press, {13, 0}}));
    EXPECT_EQ(quits, 1);
}

/* ------------------------------- draw_tabs ------------------------------- */

TEST(draw_tabs, ActiveAndSelect)
{
    x::term::Grid grid(x::term::Size{20, 1});
    x::term::Hits hits;
    std::size_t selected = 9;
    const std::vector<std::string> names = {"one", "two"};
    const x::term::Theme theme = x::term::dark_theme();

    x::term::draw_tabs(grid, {0, 0, 20, 1}, names, 1, theme, &hits, [&selected](const std::size_t index) {selected = index;});
    EXPECT_EQ(grid.line(0), " one   two");
    EXPECT_EQ(grid.at(7, 0).style, theme.selected());
    EXPECT_TRUE(hits.handle(x::term::Mouse{x::term::MouseButton::Left, x::term::MouseAction::Press, {1, 0}}));
    EXPECT_EQ(selected, 0u);
}

TEST(draw_tabs, ActiveStaysInSight)
{
    x::term::Grid grid(x::term::Size{8, 1});
    const std::vector<std::string> names = {"first", "second", "last"};

    x::term::draw_tabs(grid, {0, 0, 8, 1}, names, 2, x::term::dark_theme());
    EXPECT_TRUE(has_(grid, 0, "last"));
}

/* ------------------------------- draw_message ------------------------------- */

TEST(draw_message, IconAndWrap)
{
    x::term::Grid grid(x::term::Size{10, 4});

    EXPECT_EQ(x::term::draw_message(grid, {0, 0, 10, 4}, "disk almost full", x::term::Tone::Warn, x::term::dark_theme()), 3);
    EXPECT_EQ(grid.line(0), "! disk");
    EXPECT_EQ(grid.line(1), "  almost");
    EXPECT_EQ(grid.line(2), "  full");
    EXPECT_EQ(x::term::draw_message(grid, {0, 0, 0, 0}, "x", x::term::Tone::Normal, x::term::dark_theme()), 0);
}
