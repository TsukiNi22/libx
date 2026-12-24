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
##  @file code.cpp

File Description:
##  Unit tests of code
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/pairing/code.hpp"
#include <gtest/gtest.h>

/* ------------------------------- code ------------------------------- */

TEST(code, Random)
{
    const std::string code = x::security::random_code(9);

    ASSERT_EQ(code.size(), 11u);
    EXPECT_EQ(code[3], '-');
    EXPECT_EQ(code[7], '-');
    EXPECT_EQ(code.find_first_not_of("0123456789ABCDEFGHJKMNPQRSTVWXYZ-"), std::string::npos);
    EXPECT_TRUE(x::security::random_code(0).empty());
}

TEST(code, Normalize)
{
    EXPECT_EQ(x::security::normalize_code("o-i l"), "011");
    EXPECT_EQ(x::security::normalize_code("k7f-29q-xm4"), "K7F29QXM4");
    EXPECT_EQ(x::security::normalize_code("\tK7F-29Q-XM4\r\n"), "K7F29QXM4");
    EXPECT_EQ(x::security::normalize_code(""), "");
}

TEST(code, Group)
{
    EXPECT_EQ(x::security::group_code("K7F29QXM4"), "K7F-29Q-XM4");
    EXPECT_EQ(x::security::group_code("K7F2"), "K7F-2");
    EXPECT_EQ(x::security::group_code(""), "");
}
