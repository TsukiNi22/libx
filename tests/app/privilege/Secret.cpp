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
##  @file Secret.cpp

File Description:
##  Unit tests of a secret kept in its own pages
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/privilege/Secret.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <utility>

/* ------------------------------- secret ------------------------------- */

TEST(Secret, Zeros)
{
    const x::app::Secret secret(32);

    ASSERT_EQ(secret.size(), 32U);
    EXPECT_TRUE(std::ranges::all_of(secret.bytes(), [](const std::byte byte) {return byte == std::byte{0};}));
}

TEST(Secret, Taken)
{
    std::string text = "open sesame";
    const x::app::Secret secret = x::app::Secret::take(text);

    EXPECT_EQ(secret.view(), "open sesame");
    EXPECT_TRUE(text.empty());
}

TEST(Secret, Empty)
{
    std::string text;
    x::app::Secret secret = x::app::Secret::take(text);

    EXPECT_TRUE(secret.empty());
    EXPECT_TRUE(x::app::Secret().view().empty());
    secret.wipe();
    EXPECT_TRUE(secret.empty());
}

TEST(Secret, MovedThenWiped)
{
    std::string text = "word";
    x::app::Secret first = x::app::Secret::take(text);
    x::app::Secret second(std::move(first));

    EXPECT_TRUE(first.empty()); // NOLINT: the state left by the move
    EXPECT_EQ(second.view(), "word");
    x::app::Secret third(8);
    third = std::move(second);
    EXPECT_EQ(third.view(), "word");
    third.wipe();
    EXPECT_TRUE(third.empty());
}
