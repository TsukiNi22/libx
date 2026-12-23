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
##  @file random.cpp

File Description:
##  Unit tests of random
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include <gtest/gtest.h>

/* ------------------------------- random ------------------------------- */

TEST(random, Sizes)
{
    EXPECT_TRUE(x::security::random_bytes(0).empty());
    EXPECT_EQ(x::security::random_bytes(100).size(), 100u);
    EXPECT_NE(x::security::random_bytes(32), x::security::random_bytes(32));
}

TEST(random, Identifier)
{
    const std::string id = x::security::random_id();

    EXPECT_EQ(id.size(), 24u);
    EXPECT_EQ(id.find_first_not_of("0123456789abcdef"), std::string::npos);
    EXPECT_NE(id, x::security::random_id());
}
