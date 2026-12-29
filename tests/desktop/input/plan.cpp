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
##  @file plan.cpp

File Description:
##  Unit tests of the text plan
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/input/plan.hpp"
#include <gtest/gtest.h>
#include <vector>

static x::desktop::KeyTap tap(const int evdev)
{
    return {{evdev, true}, {evdev, false}};
}

/* ------------------------------- PlanText ------------------------------- */

TEST(PlanText, UsLayoutWhenUnknown)
{
    std::size_t dropped = 0;
    const std::vector<x::desktop::KeyTap> taps = x::desktop::plan_text(x::desktop::Layout(), "aA\r\n\t é", &dropped);

    EXPECT_EQ(dropped, 1u); // told, not lost unseen

    ASSERT_EQ(taps.size(), 5u); // "é" is not of the US layout
    EXPECT_EQ(taps[0], tap(30));
    EXPECT_EQ(taps[1], (x::desktop::KeyTap{{42, true}, {30, true}, {30, false}, {42, false}}));
    EXPECT_EQ(taps[2], tap(28));
    EXPECT_EQ(taps[3], tap(15));
    EXPECT_EQ(taps[4], tap(57));
    EXPECT_TRUE(x::desktop::plan_text(x::desktop::Layout(), "").empty());
}

TEST(PlanText, KeysOfTheLayout)
{
    x::desktop::Layout layout;

    layout.add(U'a', {16, false, false});
    layout.add(U'@', {11, false, true});
    const std::vector<x::desktop::KeyTap> taps = x::desktop::plan_text(layout, "a@");

    ASSERT_EQ(taps.size(), 2u);
    EXPECT_EQ(taps[0], tap(16));
    EXPECT_EQ(taps[1], (x::desktop::KeyTap{{100, true}, {11, true}, {11, false}, {100, false}}));
}

TEST(PlanText, DeadKeyThenLetter)
{
    x::desktop::Layout layout;

    layout.add(U'e', {18, false, false});
    layout.addDead(0xfe52, {26, false, false}); // circumflex
    const std::vector<x::desktop::KeyTap> taps = x::desktop::plan_text(layout, "ê");

    ASSERT_EQ(taps.size(), 2u);
    EXPECT_EQ(taps[0], tap(26));
    EXPECT_EQ(taps[1], tap(18));
}

TEST(PlanText, UnicodeInputForTheRest)
{
    x::desktop::Layout layout;

    layout.add(U'2', {3, false, false});
    layout.add(U'0', {11, false, false});
    layout.add(U'a', {30, false, false});
    layout.add(U'c', {46, false, false});
    const std::vector<x::desktop::KeyTap> taps = x::desktop::plan_text(layout, "€"); // U+20AC

    ASSERT_EQ(taps.size(), 6u); // ctrl + shift + u, four digits, space
    EXPECT_EQ(taps[0], (x::desktop::KeyTap{{29, true}, {42, true}, {22, true}, {22, false}, {42, false}, {29, false}}));
    EXPECT_EQ(taps[1], tap(3));
    EXPECT_EQ(taps[5], tap(57));
    std::size_t dropped = 0;
    EXPECT_TRUE(x::desktop::plan_text(layout, "é", &dropped).empty()); // U+00E9: no key for "e" and "9"
    EXPECT_EQ(dropped, 1u);
}
