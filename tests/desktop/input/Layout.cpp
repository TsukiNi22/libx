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
##  @file Layout.cpp

File Description:
##  Unit tests of the Layout
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/input/Layout.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Layout ------------------------------- */

TEST(Layout, EmptyByDefault)
{
    const x::desktop::Layout layout;

    EXPECT_FALSE(layout.isLoaded());
    EXPECT_EQ(layout.name(), "");
    EXPECT_FALSE(layout.find(U'a').has_value());
    EXPECT_EQ(layout.textOf("KeyA", false, false), "");
    EXPECT_EQ(layout.codeOf("a"), "");
}

TEST(Layout, BothDirections)
{
    x::desktop::Layout layout;

    layout.setName("fr");
    layout.add(U'a', {16, false, false}); // AZERTY
    layout.add(U'é', {3, false, false});
    EXPECT_TRUE(layout.isLoaded());
    EXPECT_EQ(layout.name(), "fr");
    EXPECT_EQ(layout.textOf("KeyQ", false, false), "a");
    EXPECT_EQ(layout.textOf("KeyQ", true, false), "");
    EXPECT_EQ(layout.textOf("NoSuchKey", false, false), "");
    EXPECT_EQ(layout.codeOf("a"), "KeyQ");
    EXPECT_EQ(layout.codeOf("A"), "KeyQ");
    EXPECT_EQ(layout.codeOf("É"), "Digit2");
    EXPECT_EQ(layout.codeOf("ab"), "");
    EXPECT_EQ(layout.codeOf(""), "");
}

TEST(Layout, FewestModifiersWin)
{
    x::desktop::Layout layout;

    layout.add(U'1', {2, false, true});
    layout.add(U'1', {2, true, false});
    layout.add(U'1', {2, true, true});
    EXPECT_EQ(layout.find(U'1'), (x::desktop::LayoutKey{2, true, false}));
    EXPECT_EQ(layout.character(2, false, true), std::optional<char32_t>(U'1'));
}

TEST(Layout, FirstDeadKeyKeptAndClear)
{
    x::desktop::Layout layout;

    layout.add(U'a', {30, false, false});
    layout.addDead(0xfe52, {26, false, false});
    layout.addDead(0xfe52, {27, false, false});
    EXPECT_EQ(layout.dead(0xfe52)->evdev, 26);
    EXPECT_FALSE(layout.dead(0xfe50).has_value());
    layout.clear();
    EXPECT_FALSE(layout.isLoaded());
    EXPECT_FALSE(layout.dead(0xfe52).has_value());
}
