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
##  @file system.cpp

File Description:
##  Unit tests of the calls about the process and the machine
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/system.hpp"
#include <gtest/gtest.h>

/* ------------------------------- system ------------------------------- */

TEST(System, UtcTime)
{
    const std::tm start = x::app::utc_time(0);
    const std::tm later = x::app::utc_time(86400 + 3661);

    EXPECT_EQ(start.tm_year, 70);
    EXPECT_EQ(start.tm_yday, 0);
    EXPECT_EQ(start.tm_hour, 0);
    EXPECT_EQ(later.tm_mday, 2);
    EXPECT_EQ(later.tm_hour, 1);
    EXPECT_EQ(later.tm_min, 1);
    EXPECT_EQ(later.tm_sec, 1);
}

TEST(System, Utf8Console)
{
    EXPECT_NO_THROW(x::app::utf8_console());
    EXPECT_NO_THROW(x::app::utf8_console()); // twice is the same
}

// Not under Windows: it would close the console of the tests run alone in theirs
TEST(System, ReleaseConsole)
{
    #ifdef _WIN32
        GTEST_SKIP() << "closes the console of the tests";
    #else
        EXPECT_NO_THROW(x::app::release_console());
    #endif
}
