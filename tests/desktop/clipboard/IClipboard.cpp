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
##  @file IClipboard.cpp

File Description:
##  Unit tests of the clipboard access
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeClipboard.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <string>

/* ------------------------------- IClipboard ------------------------------- */

TEST(IClipboard, TextShortcut)
{
    x::testkit::FakeClipboard clipboard;

    EXPECT_EQ(clipboard.text(), "");
    ASSERT_TRUE(clipboard.write("hello"));
    EXPECT_EQ(clipboard.text(), "hello");
    EXPECT_EQ(clipboard.text(2), ""); // over the limit
}

TEST(IClipboard, NoPictureByDefault)
{
    x::testkit::FakeClipboard clipboard;

    EXPECT_FALSE(clipboard.writePicture("\x89PNG", "image/png"));
    EXPECT_TRUE(clipboard.types().empty());
}

TEST(IClipboard, NoSessionNoBackend)
{
    std::string error;
    const std::unique_ptr<x::desktop::IClipboard> clipboard = x::desktop::create_clipboard({.session = {}}, error);

    EXPECT_EQ(clipboard, nullptr);
    EXPECT_EQ(error, "no graphical session");
}
