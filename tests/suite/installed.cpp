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
##  @file installed.cpp

File Description:
##  Unit tests of installed_app
\**************************************************************/

#include "x/suite/installed.hpp"
#include <gtest/gtest.h>

/* ------------------------------- installed_app ------------------------------- */

TEST(InstalledApp, NothingUnderAnUnknownName)
{
    EXPECT_FALSE(x::suite::installed_app("x-no-such-application-of-the-suite"));
}

TEST(InstalledApp, ANameIsNoPath)
{
    for (const char* name: {"", "..", "a\\b", "a/b", "c:", "-x"}) EXPECT_FALSE(x::suite::installed_app(name)) << name;
}
