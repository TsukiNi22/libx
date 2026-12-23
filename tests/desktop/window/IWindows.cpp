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
##  @file IWindows.cpp

File Description:
##  Unit tests of the window access
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeWindows.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <string>

/* ------------------------------- IWindows ------------------------------- */

TEST(IWindows, InfoOfOneWindow)
{
    x::testkit::FakeWindows windows;
    const std::uint64_t id = windows.open({.title = "editor", .frame = {}});

    ASSERT_TRUE(windows.info(id).has_value());
    EXPECT_EQ(windows.info(id)->title, "editor");
    EXPECT_FALSE(windows.info(id + 1).has_value());
}

TEST(IWindows, NoSessionNoBackend)
{
    std::string error;
    const std::unique_ptr<x::desktop::IWindows> windows = x::desktop::create_windows({.session = {}, .shell = {}}, error);

    EXPECT_EQ(windows, nullptr);
    EXPECT_EQ(error, "no graphical session");
}
