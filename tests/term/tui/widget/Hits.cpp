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
##  @file Hits.cpp

File Description:
##  Unit tests of Hits
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/tui/widget/Hits.hpp>
#include <gtest/gtest.h>

static x::term::Mouse click_(const int x, const int y)
{
    return {x::term::MouseButton::Left, x::term::MouseAction::Press, {x, y}};
}

/* ------------------------------- Hits ------------------------------- */

TEST(Hits, LastAddedWins)
{
    x::term::Hits hits;
    int first = 0;
    int second = 0;

    hits.add({0, 0, 10, 1}, [&first] {++first;});
    hits.add({2, 0, 2, 1}, [&second] {++second;});
    EXPECT_TRUE(hits.handle(click_(3, 0)));
    EXPECT_TRUE(hits.handle(click_(0, 0)));
    EXPECT_EQ(first, 1);
    EXPECT_EQ(second, 1);
}

TEST(Hits, Ignored)
{
    x::term::Hits hits;

    hits.add({0, 0, 1, 1}, [] {FAIL() << "not a left press on the area";});
    EXPECT_FALSE(hits.handle(click_(5, 5)));
    EXPECT_FALSE(hits.handle(x::term::Mouse{x::term::MouseButton::Right, x::term::MouseAction::Press, {0, 0}}));
    EXPECT_FALSE(hits.handle(x::term::Mouse{x::term::MouseButton::Left, x::term::MouseAction::Release, {0, 0}}));
    EXPECT_FALSE(hits.handle(x::term::Key{x::term::KeyCode::Enter}));
    hits.clear();
    EXPECT_FALSE(hits.handle(click_(0, 0)));
}

TEST(Hits, ActionMayClear)
{
    x::term::Hits hits;

    hits.add({0, 0, 1, 1}, [&hits] {hits.clear();});
    EXPECT_TRUE(hits.handle(click_(0, 0)));
    EXPECT_FALSE(hits.handle(click_(0, 0)));
}
