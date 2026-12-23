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
##  @file shortcuts.cpp

File Description:
##  Unit tests of the common shortcuts
\**************************************************************/

#include "x/design/shortcuts.hpp"
#include "x/design/Texts.hpp"
#include <gtest/gtest.h>
#include <algorithm>

TEST(Shortcuts, FindById)
{
    const x::design::Shortcut* quit = x::design::find_shortcut("quit");

    ASSERT_NE(quit, nullptr);
    EXPECT_EQ(quit->keys, "Ctrl+Q");
    EXPECT_EQ(x::design::find_shortcut("no-such-shortcut"), nullptr);
    EXPECT_EQ(x::design::find_shortcut(""), nullptr);
}

TEST(Shortcuts, SplitKeys)
{
    EXPECT_EQ(x::design::split_keys("q; Ctrl+Q"), (std::vector<std::string_view>{"q", "Ctrl+Q"}));
    EXPECT_EQ(x::design::split_keys("Ctrl+;"), (std::vector<std::string_view>{"Ctrl+;"}));
    EXPECT_TRUE(x::design::split_keys("").empty());
}

TEST(Shortcuts, EveryLabelIsInBothLanguages)
{
    const x::design::Texts english(x::design::Language::En);
    const x::design::Texts french(x::design::Language::Fr);

    for (const x::design::Shortcut& shortcut: x::design::shortcuts) {
        EXPECT_TRUE(english.has(shortcut.text)) << shortcut.text;
        EXPECT_TRUE(french.has(shortcut.text)) << shortcut.text;
    }
}

// Two actions on one key of one interface: the second would never run
TEST(Shortcuts, KeysAreNotShared)
{
    for (const std::string_view x::design::Shortcut::* interface_keys: {&x::design::Shortcut::keys, &x::design::Shortcut::web}) {
        std::vector<std::string_view> used;

        for (const x::design::Shortcut& shortcut: x::design::shortcuts)
            for (const std::string_view key: x::design::split_keys(shortcut.*interface_keys)) {
                EXPECT_EQ(std::ranges::find(used, key), used.end()) << key;
                used.push_back(key);
            }
    }
}
