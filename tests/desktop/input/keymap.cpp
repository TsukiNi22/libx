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
##  @file keymap.cpp

File Description:
##  Unit tests of the key table
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/input/keymap.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Keymap ------------------------------- */

TEST(Keymap, CodesOfEverySystem)
{
    const std::optional<x::desktop::KeyInfo> a = x::desktop::key_info("KeyA");
    const std::optional<x::desktop::KeyInfo> up = x::desktop::key_info("ArrowUp");

    ASSERT_TRUE(a && up);
    EXPECT_EQ(a->evdev, 30);
    EXPECT_EQ(a->scancode, 0x1E);
    EXPECT_FALSE(a->extended);
    EXPECT_EQ(a->mac, 0);
    EXPECT_EQ(up->scancode, 0x48);
    EXPECT_TRUE(up->extended);
    EXPECT_EQ(x::desktop::key_info("Pause")->virtualKey, 0x13);
}

TEST(Keymap, UnknownCode)
{
    EXPECT_FALSE(x::desktop::key_info("").has_value());
    EXPECT_FALSE(x::desktop::key_info("keya").has_value());
}

TEST(Keymap, BackToTheCode)
{
    EXPECT_EQ(x::desktop::code_from_evdev(30), "KeyA");
    EXPECT_EQ(x::desktop::code_from_evdev(125), "MetaLeft"); // not its "OSLeft" alias
    EXPECT_EQ(x::desktop::code_from_evdev(9999), "");
    EXPECT_EQ(x::desktop::code_from_scancode(0x48, true), "ArrowUp");
    EXPECT_EQ(x::desktop::code_from_scancode(0x48, false), "Numpad8");
    EXPECT_EQ(x::desktop::code_from_scancode(0, false), "");
    EXPECT_EQ(x::desktop::code_from_mac(0), "KeyA");
    EXPECT_EQ(x::desktop::code_from_mac(-1), "");
}

TEST(Keymap, TextOfTheUsLayout)
{
    EXPECT_EQ(x::desktop::text_key(U'a')->code, "KeyA");
    EXPECT_FALSE(x::desktop::text_key(U'a')->shift);
    EXPECT_TRUE(x::desktop::text_key(U'A')->shift);
    EXPECT_EQ(x::desktop::text_key(U'!')->code, "Digit1");
    EXPECT_EQ(x::desktop::text_key(U'?')->code, "Slash");
    EXPECT_TRUE(x::desktop::text_key(U'?')->shift);
    EXPECT_EQ(x::desktop::text_key(U'\n')->code, "Enter");
    EXPECT_FALSE(x::desktop::text_key(U'\0').has_value());
    EXPECT_FALSE(x::desktop::text_key(U'é').has_value());
}
