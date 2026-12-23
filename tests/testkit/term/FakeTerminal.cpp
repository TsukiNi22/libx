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
##  @file FakeTerminal.cpp

File Description:
##  Unit tests of FakeTerminal
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/term/FakeTerminal.hpp"
#include <gtest/gtest.h>
#include <array>

/* ------------------------------- FakeTerminal ------------------------------- */

TEST(FakeTerminal, ScriptedInput)
{
    x::testkit::FakeTerminal terminal;
    std::array<char, 2> buffer = {};

    terminal.type("abc");
    terminal.type("");
    terminal.idle();
    EXPECT_EQ(terminal.read(buffer, std::chrono::milliseconds{0}), 2u);
    EXPECT_EQ(terminal.read(buffer, std::chrono::milliseconds{0}), 1u);
    EXPECT_EQ(terminal.read(buffer, std::chrono::milliseconds{0}), 0u);
    EXPECT_EQ(terminal.read(buffer, std::chrono::milliseconds{0}), x::term::ITerminal::CLOSED);
}

TEST(FakeTerminal, ScreenAndState)
{
    x::testkit::FakeTerminal terminal({10, 2});

    terminal.leave(); // never entered
    terminal.enter({false, false, false, false});
    terminal.write("hi");
    terminal.leave();
    terminal.leave();
    EXPECT_EQ(terminal.entered(), 1);
    EXPECT_EQ(terminal.left(), 1);
    EXPECT_FALSE(terminal.modes().mouse);
    EXPECT_EQ(terminal.output(), "hi");
    EXPECT_EQ(terminal.screen().screen().line(0), "hi");
    terminal.resize({4, 4});
    EXPECT_EQ(terminal.size(), (x::term::Size{4, 4}));
}
