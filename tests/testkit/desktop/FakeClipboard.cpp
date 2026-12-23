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
##  @file FakeClipboard.cpp

File Description:
##  Unit tests of the FakeClipboard
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeClipboard.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- FakeClipboard ------------------------------- */

TEST(FakeClipboard, ReadAndWrite)
{
    x::testkit::FakeClipboard clipboard;

    EXPECT_TRUE(clipboard.types().empty());
    EXPECT_EQ(clipboard.read("text/plain", 10).status, x::desktop::ClipStatus::Missing);
    EXPECT_FALSE(clipboard.write(""));
    EXPECT_FALSE(clipboard.write(std::string(1024 * 1024 + 1, 'a')));
    ASSERT_TRUE(clipboard.write("abc"));
    EXPECT_EQ(clipboard.types(), std::vector<std::string>{"text/plain"});
    EXPECT_EQ(clipboard.read("text/plain", 3).data, "abc");
    EXPECT_EQ(clipboard.read("text/plain", 2).status, x::desktop::ClipStatus::TooBig);
    EXPECT_EQ(clipboard.name(), "fake");
}

TEST(FakeClipboard, WatchTellsOtherPrograms)
{
    x::testkit::FakeClipboard clipboard;
    std::vector<std::string> told;

    clipboard.watch([&told](const std::string& text) {told.push_back(text);});
    clipboard.write("mine");
    clipboard.copy({{"text/plain", "theirs"}});
    clipboard.copy({{"image/png", "PNG"}});
    clipboard.watch({});
    clipboard.copy({{"text/plain", "later"}});
    EXPECT_EQ(told, std::vector<std::string>{"theirs"});
}
