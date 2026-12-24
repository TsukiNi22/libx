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
##  @file hotkey.cpp

File Description:
##  Unit tests of the combinations and of the presses in a row
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/input/hotkey.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- Combinations ------------------------------- */

TEST(HotKey, WrittenInAnyCaseAndSpacing)
{
    std::string error;
    const std::optional<x::desktop::KeyCombination> keys = x::desktop::parse_combination(" control + ALT +  k ", error);

    ASSERT_TRUE(keys.has_value()) << error;
    EXPECT_EQ(x::desktop::combination_text(*keys), "Ctrl+Alt+K");
    EXPECT_EQ(x::desktop::portal_trigger(*keys), "CTRL+ALT+k");
    EXPECT_EQ(keys->virtualKey, 0x4Bu);
    EXPECT_EQ(error, "");
}

TEST(HotKey, TheStopKey)
{
    std::string error;
    const std::optional<x::desktop::KeyCombination> keys = x::desktop::parse_combination("Super+Backspace", error);

    ASSERT_TRUE(keys.has_value()) << error;
    EXPECT_EQ(x::desktop::combination_text(*keys), "Super+Backspace");
    EXPECT_EQ(x::desktop::portal_trigger(*keys), "LOGO+BackSpace");
}

TEST(HotKey, KeysThatTypeNothingNeedNoModifier)
{
    std::string error;

    EXPECT_TRUE(x::desktop::parse_combination("F5", error).has_value());
    EXPECT_TRUE(x::desktop::parse_combination("Pause", error).has_value());
}

TEST(HotKey, ATypingKeyAloneIsRefused)
{
    std::string error;

    EXPECT_FALSE(x::desktop::parse_combination("k", error).has_value());
    EXPECT_NE(error.find("Ctrl"), std::string::npos);
    EXPECT_FALSE(x::desktop::parse_combination("Shift+K", error).has_value());
}

TEST(HotKey, NotUnderstood)
{
    std::string error;

    for (const char* text: {"", "Ctrl+", "+K", "Hyper+K", "Ctrl+nokey", "Ctrl+F25", "K+Ctrl"}) {
        EXPECT_FALSE(x::desktop::parse_combination(text, error).has_value()) << text;
        EXPECT_NE(error, "") << text;
    }
}

TEST(HotKey, PressesInARow)
{
    x::desktop::PressCounter counter;
    const std::chrono::steady_clock::time_point start{std::chrono::seconds(100)};

    EXPECT_EQ(counter.press(start), 1);
    EXPECT_EQ(counter.press(start + std::chrono::milliseconds(100)), 2);
    EXPECT_EQ(counter.press(start + std::chrono::milliseconds(699)), 3);
    EXPECT_EQ(counter.press(start + std::chrono::milliseconds(1299)), 1);
}
