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
##  @file List.cpp

File Description:
##  Unit tests of List
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/tui/widget/List.hpp>
#include <gtest/gtest.h>
#include <string>

static x::term::ListRow row_(const std::size_t index)
{
    return {"item " + std::to_string(index), std::to_string(index), x::term::Tone::Normal};
}

/* ------------------------------- List ------------------------------- */

TEST(List, SelectionStaysInside)
{
    x::term::List list;

    list.move(1); // empty: nothing
    EXPECT_EQ(list.selected(), 0u);
    list.resize(10);
    list.select(20);
    EXPECT_EQ(list.selected(), 9u);
    list.move(-100);
    EXPECT_EQ(list.selected(), 0u);
    list.select(9);
    list.resize(3);
    EXPECT_EQ(list.selected(), 2u);
    list.resize(0);
    EXPECT_EQ(list.selected(), 0u);
}

TEST(List, KeysAndScroll)
{
    x::term::List list;
    x::term::Grid grid(x::term::Size{12, 3});

    list.resize(10);
    EXPECT_TRUE(list.handle(x::term::Key{x::term::KeyCode::End}));
    list.draw(grid, {0, 0, 12, 3}, row_, x::term::dark_theme());
    EXPECT_EQ(list.top(), 7u);
    EXPECT_EQ(grid.line(2), "item 9     9");
    EXPECT_TRUE(list.handle(x::term::Key{x::term::KeyCode::PageUp}));
    EXPECT_EQ(list.selected(), 7u);
    EXPECT_TRUE(list.handle(x::term::Key{x::term::KeyCode::Home}));
    list.draw(grid, {0, 0, 12, 3}, row_, x::term::dark_theme());
    EXPECT_EQ(list.top(), 0u);
    EXPECT_FALSE(list.handle(x::term::Key{x::term::KeyCode::Enter}));
    EXPECT_FALSE(list.handle(x::term::Key{x::term::KeyCode::Down, 0, 0, true}));
}

TEST(List, Mouse)
{
    x::term::List list;
    x::term::Grid grid(x::term::Size{12, 5});

    list.resize(2);
    list.draw(grid, {0, 0, 12, 5}, row_, x::term::dark_theme());
    EXPECT_TRUE(list.handle(x::term::Mouse{x::term::MouseButton::Left, x::term::MouseAction::Press, {1, 1}}));
    EXPECT_EQ(list.selected(), 1u);
    EXPECT_TRUE(list.handle(x::term::Mouse{x::term::MouseButton::WheelUp, x::term::MouseAction::Press, {1, 1}}));
    EXPECT_EQ(list.selected(), 0u);
    EXPECT_FALSE(list.handle(x::term::Mouse{x::term::MouseButton::Left, x::term::MouseAction::Press, {1, 4}}));
    EXPECT_FALSE(list.handle(x::term::Mouse{x::term::MouseButton::Left, x::term::MouseAction::Press, {50, 0}}));
}
