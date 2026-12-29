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
##  @file TextField.cpp

File Description:
##  Unit tests of TextField
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/tui/widget/TextField.hpp>
#include <gtest/gtest.h>
#include <string>

static void press_(x::term::TextField& field, const char* name)
{
    EXPECT_TRUE(field.handle(*x::term::parse_key(name))) << name;
}

/* ------------------------------- TextField ------------------------------- */

TEST(TextField, Editing)
{
    x::term::TextField field("héllo");

    press_(field, "backspace");
    press_(field, "home");
    press_(field, "delete");
    press_(field, "right");
    press_(field, "x");
    press_(field, "left");
    press_(field, "end");
    press_(field, "!");
    EXPECT_EQ(field.text(), "éxll!");
    EXPECT_FALSE(field.handle(x::term::Key{x::term::KeyCode::Enter}));
    EXPECT_FALSE(field.handle(x::term::Key{x::term::KeyCode::Tab}));
}

TEST(TextField, ControlKeys)
{
    x::term::TextField field("one two  ");

    press_(field, "ctrl+w");
    EXPECT_EQ(field.text(), "one ");
    press_(field, "ctrl+a");
    press_(field, "ctrl+k");
    EXPECT_EQ(field.text(), "");
    field.set("abc");
    press_(field, "left");
    press_(field, "ctrl+u");
    EXPECT_EQ(field.text(), "c");
    press_(field, "ctrl+e");
    EXPECT_FALSE(field.handle(*x::term::parse_key("ctrl+z")));
}

TEST(TextField, PasteAndLimit)
{
    x::term::TextField field;

    EXPECT_TRUE(field.handle(x::term::Paste{"a\nb\tc"}));
    EXPECT_EQ(field.text(), "abc");
    EXPECT_FALSE(field.cut());
    field.set(std::string(5000, 'x'));
    EXPECT_EQ(field.text().size(), 4096u);
    EXPECT_TRUE(field.cut()); // dropped, and told

    x::term::Grid grid(x::term::Size{5, 1});
    static_cast<void>(field.draw(grid, {0, 0, 5, 1}, x::term::dark_theme()));
    EXPECT_EQ(grid.line(0), "xxx !");
    press_(field, "backspace");
    EXPECT_FALSE(field.cut());

    EXPECT_TRUE(field.handle(x::term::Paste{"ab", true}));
    EXPECT_TRUE(field.cut()); // cut before it reached the field
}

TEST(TextField, ScrollsAndMasks)
{
    x::term::Grid grid(x::term::Size{5, 1});
    x::term::TextField field("abcdefgh");

    EXPECT_EQ(field.draw(grid, {0, 0, 5, 1}, x::term::dark_theme()), (x::term::Point{4, 0}));
    EXPECT_EQ(grid.line(0), "efgh");

    x::term::TextField secret("abc", true);
    EXPECT_EQ(secret.draw(grid, {0, 0, 5, 1}, x::term::dark_theme()), (x::term::Point{3, 0}));
    EXPECT_EQ(grid.line(0), "•••");
    EXPECT_EQ(secret.text(), "abc");
}
