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
##  @file unicode.cpp

File Description:
##  Unit tests of unicode
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/text/unicode.hpp>
#include <gtest/gtest.h>

// First character of a text and the bytes it took
static std::pair<char32_t, std::size_t> first_(std::string_view text)
{
    std::size_t pos = 0;
    const char32_t ch = x::term::decode_utf8(text, pos);

    return {ch, pos};
}

/* ------------------------------- utf8 ------------------------------- */

TEST(utf8, Decode)
{
    EXPECT_EQ(first_("é"), (std::pair<char32_t, std::size_t>{U'é', 2}));
    EXPECT_EQ(first_("€"), (std::pair<char32_t, std::size_t>{U'€', 3}));
    EXPECT_EQ(first_("😀"), (std::pair<char32_t, std::size_t>{U'😀', 4}));
}

TEST(utf8, Malformed)
{
    const std::pair<char32_t, std::size_t> replaced{0xFFFD, 1};

    for (const char* text: {"\xff", "\x80", "\xc0\xaf", "\xe0\x80\xaf", "\xed\xa0\x80", "\xe2\x82"})
        EXPECT_EQ(first_(text), replaced);
}

TEST(utf8, EncodeAndConvert)
{
    std::string out;

    x::term::encode_utf8(U'€', out);
    x::term::encode_utf8(0xD800, out);
    EXPECT_EQ(out, "€\xef\xbf\xbd");
    EXPECT_EQ(x::term::to_utf32("aé€😀"), U"aé€😀");
    EXPECT_EQ(x::term::to_utf8(U"aé€😀"), "aé€😀");
    EXPECT_EQ(x::term::utf8_length('a'), 1u);
    EXPECT_EQ(x::term::utf8_length('\xc3'), 2u);
    EXPECT_EQ(x::term::utf8_length('\xe2'), 3u);
    EXPECT_EQ(x::term::utf8_length('\xf0'), 4u);
    EXPECT_EQ(x::term::utf8_length('\x80'), 1u);
}

/* ------------------------------- width ------------------------------- */

TEST(char_width, Cells)
{
    EXPECT_EQ(x::term::char_width(U'a'), 1);
    EXPECT_EQ(x::term::char_width(U'é'), 1);
    EXPECT_EQ(x::term::char_width(U'漢'), 2);
    EXPECT_EQ(x::term::char_width(U'😀'), 2);
    EXPECT_EQ(x::term::char_width(U'\u0301'), 0);
    EXPECT_EQ(x::term::char_width(U'\t'), 0);
    EXPECT_EQ(x::term::char_width(0x7F), 0);
}

TEST(ascii_of, LookAlikes)
{
    EXPECT_EQ(x::term::ascii_of(U'a'), 'a');
    EXPECT_EQ(x::term::ascii_of(U'─'), '-');
    EXPECT_EQ(x::term::ascii_of(U'│'), '|');
    EXPECT_EQ(x::term::ascii_of(U'╭'), '+');
    EXPECT_EQ(x::term::ascii_of(U'…'), '~');
    EXPECT_EQ(x::term::ascii_of(U'é'), 'e');
    EXPECT_EQ(x::term::ascii_of(U'漢'), '?');
}
