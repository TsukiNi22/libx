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
##  @file layout.cpp

File Description:
##  Unit tests of layout
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/text/layout.hpp>
#include <gtest/gtest.h>

/* ------------------------------- layout ------------------------------- */

TEST(layout, Width)
{
    EXPECT_EQ(x::term::text_width(""), 0);
    EXPECT_EQ(x::term::text_width("a漢e\xcc\x81"), 4);
}

TEST(layout, Fit)
{
    EXPECT_EQ(x::term::fit_text("hello", 10), "hello");
    EXPECT_EQ(x::term::fit_text("hello", 4), "hel…");
    EXPECT_EQ(x::term::fit_text("hello", 0), "");
    EXPECT_EQ(x::term::fit_text("漢漢漢", 4), "漢…");
}

TEST(layout, Pad)
{
    EXPECT_EQ(x::term::pad_text("ab", 4), "ab  ");
    EXPECT_EQ(x::term::pad_text("ab", 4, true), "  ab");
    EXPECT_EQ(x::term::pad_text("abcdef", 3), "ab…");
}

TEST(layout, Wrap)
{
    EXPECT_EQ(x::term::wrap_text("one two three", 7), (std::vector<std::string>{"one two", "three"}));
    EXPECT_EQ(x::term::wrap_text("abcdefgh", 3), (std::vector<std::string>{"abc", "def", "gh"}));
    EXPECT_EQ(x::term::wrap_text("a\n\nb", 10), (std::vector<std::string>{"a", "", "b"}));
    EXPECT_EQ(x::term::wrap_text("", 5), (std::vector<std::string>{""}));
}
