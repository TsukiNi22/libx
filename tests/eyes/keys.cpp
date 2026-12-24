/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file keys.cpp

File Description:
##  Unit tests of the key chords
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/eyes/browser/keys.hpp"
#include <gtest/gtest.h>

/* ------------------------------- parse_chord ------------------------------- */

TEST(keys, Chords)
{
    const std::optional<x::eyes::KeyChord> all = x::eyes::parse_chord("Control+KeyA");
    const std::optional<x::eyes::KeyChord> upper = x::eyes::parse_chord("ShiftLeft+KeyA");
    const std::optional<x::eyes::KeyChord> enter = x::eyes::parse_chord("Enter");
    const std::optional<x::eyes::KeyChord> function = x::eyes::parse_chord("F12");

    ASSERT_TRUE(all && upper && enter && function);
    EXPECT_EQ(all->mask, 2);
    ASSERT_EQ(all->modifiers.size(), 1u);
    EXPECT_EQ(all->key.key, "a");
    EXPECT_TRUE(all->key.text.empty()); // a shortcut writes nothing
    EXPECT_EQ(upper->key.text, "A");
    EXPECT_EQ(enter->key.text, "\r");
    EXPECT_EQ(enter->key.virtualKey, 13);
    EXPECT_EQ(function->key.webdriver, "\uE03C");
}

TEST(keys, Unknown)
{
    for (const char* chord: {"", "a", "Foo", "Control+", "+KeyA", "KeyA+Control", "F13", "F0"}) {
        EXPECT_FALSE(x::eyes::parse_chord(chord).has_value()) << chord;
    }
}
