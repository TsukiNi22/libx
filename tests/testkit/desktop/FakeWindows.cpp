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
##  @file FakeWindows.cpp

File Description:
##  Unit tests of the FakeWindows
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeWindows.hpp"
#include <gtest/gtest.h>

/* ------------------------------- FakeWindows ------------------------------- */

TEST(FakeWindows, OpenActivatePlaceClose)
{
    x::testkit::FakeWindows windows;
    const std::uint64_t first = windows.open({.id = 42, .frame = {}});
    const std::uint64_t second = windows.open({.frame = {}});

    EXPECT_EQ(windows.name(), "fake");
    EXPECT_NE(first, second);
    EXPECT_EQ(windows.list().size(), 2u);
    EXPECT_EQ(windows.active(), 0u);
    EXPECT_TRUE(windows.activate(second));
    EXPECT_EQ(windows.active(), second);
    EXPECT_TRUE(windows.place(first, {1, 2, 3, 4}));
    EXPECT_EQ(windows.list()[0].frame, (x::desktop::Rect{1, 2, 3, 4}));
    EXPECT_TRUE(windows.close(second));
    EXPECT_EQ(windows.active(), 0u);
    EXPECT_EQ(windows.list().size(), 1u);
}

TEST(FakeWindows, ClosedWindow)
{
    x::testkit::FakeWindows windows;

    EXPECT_FALSE(windows.activate(1));
    EXPECT_FALSE(windows.place(1, {}));
    EXPECT_FALSE(windows.close(1));
}
