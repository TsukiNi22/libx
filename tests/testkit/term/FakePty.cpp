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
##  @file FakePty.cpp

File Description:
##  Unit tests of FakePty
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "../../term/tools/expect_code.hpp"
#include "x/testkit/term/FakePty.hpp"
#include <gtest/gtest.h>
#include <array>

/* ------------------------------- FakePty ------------------------------- */

TEST(FakePty, OutputThenEnd)
{
    x::testkit::FakePty pty;
    std::array<char, 3> buffer = {};

    EXPECT_EQ(pty.pid(), -1);
    pty.start({});
    EXPECT_GT(pty.pid(), 0);
    EXPECT_EQ(pty.read(buffer, std::chrono::milliseconds{0}), 0u);
    pty.produce("hello");
    pty.finish(4);
    EXPECT_EQ(pty.read(buffer, std::chrono::milliseconds{0}), 3u);
    EXPECT_EQ(pty.read(buffer, std::chrono::milliseconds{0}), 2u);
    EXPECT_EQ(pty.read(buffer, std::chrono::milliseconds{0}), x::term::IPty::CLOSED);
    EXPECT_EQ(pty.exitCode(), 4);
}

TEST(FakePty, WhatWasAsked)
{
    x::testkit::FakePty pty;
    x::term::PtyOptions options;

    options.program = "tool";
    EXPECT_FALSE(pty.options().has_value());
    pty.start(options);
    pty.write("a");
    pty.resize({10, 5});
    EXPECT_EQ(pty.options()->program, "tool");
    EXPECT_EQ(pty.written(), "a");
    EXPECT_EQ(pty.sizes(), (std::vector<x::term::Size>{{10, 5}}));
    EXPECT_FALSE(pty.terminated());
    pty.terminate();
    pty.write("b");
    EXPECT_TRUE(pty.terminated());
    EXPECT_EQ(pty.exitCode(), 143);
    EXPECT_EQ(pty.written(), "a");
    EXPECT_CODE(pty.start(options), InvalidAction);
}
