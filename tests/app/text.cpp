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
