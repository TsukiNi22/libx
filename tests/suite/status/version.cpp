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
##  @file version.cpp

File Description:
##  Unit tests of the versions
\**************************************************************/

#include "x/suite/status/version.hpp"
#include <gtest/gtest.h>

/* ------------------------------- version ------------------------------- */

TEST(version, FoundInTheOutputOfTheApplications)
{
    EXPECT_EQ(x::suite::find_version("xmouse 1.0.17 (OpenSSL 3.5.4)"), "1.0.17");
    EXPECT_EQ(x::suite::find_version("xnote v1.4.0\n"), "1.4.0");
    EXPECT_EQ(x::suite::find_version("v2.0.0-pre"), "2.0.0-pre");
    EXPECT_EQ(x::suite::find_version("libutils 5.3.1-53"), "5.3.1-53");
    EXPECT_EQ(x::suite::find_version("tool 3.1."), "3.1");
}

TEST(version, NoneFound)
{
    EXPECT_FALSE(x::suite::find_version("").has_value());
    EXPECT_FALSE(x::suite::find_version("command not found").has_value());
    EXPECT_FALSE(x::suite::find_version("x86_64 build 7").has_value());
}

TEST(version, Compared)
{
    EXPECT_EQ(x::suite::compare_versions("1.2", "1.2.0"), std::strong_ordering::equal);
    EXPECT_EQ(x::suite::compare_versions("v1.2.0", "1.2.0"), std::strong_ordering::equal);
    EXPECT_EQ(x::suite::compare_versions("1.10.0", "1.9.9"), std::strong_ordering::greater);
    EXPECT_EQ(x::suite::compare_versions("1.0.0-pre", "1.0.0"), std::strong_ordering::less);
    EXPECT_EQ(x::suite::compare_versions("1.0.0-pre", "0.9.0"), std::strong_ordering::greater);
    EXPECT_EQ(x::suite::compare_versions("5.3.1-53", "5.3.1"), std::strong_ordering::greater);
    EXPECT_EQ(x::suite::compare_versions("5.3.1-10", "5.3.1-9"), std::strong_ordering::greater);
    EXPECT_EQ(x::suite::compare_versions("99999999999999999999.0", "1.0"), std::strong_ordering::greater);
    EXPECT_EQ(x::suite::compare_versions("", ""), std::strong_ordering::equal);
}
