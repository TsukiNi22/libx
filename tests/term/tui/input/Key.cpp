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
##  @file Key.cpp

File Description:
##  Unit tests of Key
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/tui/input/Key.hpp>
#include <gtest/gtest.h>

/* ------------------------------- key_name ------------------------------- */

TEST(key_name, Names)
{
    EXPECT_EQ(x::term::key_name({x::term::KeyCode::Char, U'a'}), "a");
    EXPECT_EQ(x::term::key_name({x::term::KeyCode::Char, U's', 0, true}), "ctrl+s");
    EXPECT_EQ(x::term::key_name({x::term::KeyCode::Tab, 0, 0, false, false, true}), "shift+tab");
    EXPECT_EQ(x::term::key_name({x::term::KeyCode::Up, 0, 0, false, true}), "alt+up");
    EXPECT_EQ(x::term::key_name({x::term::KeyCode::Function, 0, 1}), "f1");
    EXPECT_EQ(x::term::key_name({x::term::KeyCode::Char, U' '}), "space");
    EXPECT_EQ(x::term::key_name({}), "");
}

TEST(parse_key, ReverseOfTheNames)
{
    for (const char* name: {"a", "é", "ctrl+s", "shift+tab", "alt+up", "f12", "space", "ctrl+alt+shift+pagedown", "ctrl++", "f", "+"}) {
        const std::optional<x::term::Key> key = x::term::parse_key(name);

        ASSERT_TRUE(key.has_value()) << name;
        EXPECT_EQ(x::term::key_name(*key), name);
    }
}

TEST(parse_key, Unknown)
{
    for (const char* name: {"", "ctrl+", "f13", "f0", "ab"})
        EXPECT_FALSE(x::term::parse_key(name).has_value()) << name;
}

TEST(is_key, OnlyKeys)
{
    EXPECT_TRUE(x::term::is_key(x::term::Key{x::term::KeyCode::Enter}, "enter"));
    EXPECT_FALSE(x::term::is_key(x::term::Key{x::term::KeyCode::Enter}, "escape"));
    EXPECT_FALSE(x::term::is_key(x::term::Paste{"enter"}, "enter"));
}
