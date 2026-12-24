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
##  @file text.cpp

File Description:
##  Unit tests of the text shared by the sections
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/text.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- Utf8 ------------------------------- */

TEST(Utf8, BothDirections)
{
    const std::string text = "aé€😀";
    const std::u32string decoded = x::app::to_utf32(text);

    EXPECT_EQ(decoded, U"aé€😀");
    EXPECT_EQ(x::app::to_utf8(decoded), text);
    EXPECT_TRUE(x::app::to_utf32("").empty());
}

TEST(Utf8, AppendKeepsWhatIsThere)
{
    std::string text = "a";

    x::app::encode_utf8(U'é', text);
    EXPECT_EQ(text, "aé");
}

TEST(Utf8, InvalidBytesAreReplaced)
{
    EXPECT_EQ(x::app::to_utf32("\xC0\xAF"), U"\uFFFD\uFFFD"); // longer than needed
    EXPECT_EQ(x::app::to_utf32("\xED\xA0\x80"), U"\uFFFD\uFFFD\uFFFD"); // surrogate
    EXPECT_EQ(x::app::to_utf32("\xE2\x82"), U"\uFFFD\uFFFD"); // cut short
    EXPECT_EQ(x::app::to_utf32("a\xFF" "b"), U"a\uFFFDb");
}

TEST(Text, LowerIsAsciiOnly)
{
    EXPECT_EQ(x::app::lower("Content-Type É 42"), "content-type É 42");
}

TEST(Text, TrimRemovesBlanksAtBothEnds)
{
    EXPECT_EQ(x::app::trim(" \t\r\n a b \f\v\n"), "a b");
    EXPECT_EQ(x::app::trim("ab"), "ab");
    EXPECT_EQ(x::app::trim(" \n "), "");
    EXPECT_EQ(x::app::trim(""), "");
}

TEST(Text, SplitKeepsOrLeavesEmptyParts)
{
    using Parts = std::vector<std::string_view>;

    EXPECT_EQ(x::app::split("a,b", ','), (Parts{"a", "b"}));
    EXPECT_EQ(x::app::split(",a,,b,", ','), (Parts{"", "a", "", "b", ""}));
    EXPECT_EQ(x::app::split(",a,,b,", ',', false), (Parts{"a", "b"}));
    EXPECT_EQ(x::app::split(",", ','), (Parts{"", ""}));
    EXPECT_EQ(x::app::split("abc", ','), (Parts{"abc"}));
    EXPECT_TRUE(x::app::split("", ',').empty());
    EXPECT_TRUE(x::app::split(",,", ',', false).empty());
}

TEST(Text, JoinStringsAndViews)
{
    const std::vector<std::string> strings = {"a", "", "c"};
    const std::vector<std::string_view> views = {"x", "y"};

    EXPECT_EQ(x::app::join(strings, ", "), "a, , c");
    EXPECT_EQ(x::app::join(views, ""), "xy");
    EXPECT_EQ(x::app::join(std::vector<std::string>{}, ","), "");
}

TEST(Text, ShellQuoteOnlyWhenNeeded)
{
    EXPECT_EQ(x::app::shell_quote("/usr/bin/xtool-2.0"), "/usr/bin/xtool-2.0");
    EXPECT_EQ(x::app::shell_quote("a b"), "'a b'");
    EXPECT_EQ(x::app::shell_quote(""), "''");
    EXPECT_EQ(x::app::shell_quote("it's"), "'it'\\''s'");
    EXPECT_EQ(x::app::shell_quote("$HOME;`id`\n*"), "'$HOME;`id`\n*'");
    EXPECT_EQ(x::app::shell_quote("A=1"), "'A=1'");
    EXPECT_EQ(x::app::shell_quote("~"), "'~'");
}

TEST(Text, ReservedNamesOfWindows)
{
    for (const char* name: {"con", "NUL", "aux.txt", "Com1.tar.gz", "lpt9", "con .log", "conout$", "com\u00b2"}) EXPECT_TRUE(x::app::is_reserved_name(name)) << name;
    for (const char* name: {"", "console", "com", "com10", "lpt", "a.con", "nul_", "comx"}) EXPECT_FALSE(x::app::is_reserved_name(name)) << name;
}
