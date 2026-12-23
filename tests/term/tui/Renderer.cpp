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
##  @file Renderer.cpp

File Description:
##  Unit tests of Renderer
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include <x/testkit/term/FakeTerminal.hpp>
#include <x/term/tui/Renderer.hpp>
#include <gtest/gtest.h>

/* ------------------------------- Renderer ------------------------------- */

TEST(Renderer, FrameAndCursor)
{
    x::testkit::FakeTerminal terminal({10, 2});
    x::term::Renderer renderer(terminal, {});
    x::term::Grid frame(x::term::Size{10, 2});

    frame.text(0, 0, "hi", {});
    renderer.present(frame, x::term::Point{2, 0});
    EXPECT_EQ(terminal.screen().text(), "hi\n\n");
    EXPECT_EQ(terminal.screen().cursor().at, (x::term::Point{2, 0}));
    EXPECT_TRUE(terminal.screen().cursor().visible);
    renderer.present(frame);
    EXPECT_FALSE(terminal.screen().cursor().visible);
}

TEST(Renderer, OnlyWhatChanged)
{
    x::testkit::FakeTerminal terminal({10, 2});
    x::term::Renderer renderer(terminal, {});
    x::term::Grid frame(x::term::Size{10, 2});

    frame.text(0, 0, "first", {});
    renderer.present(frame);
    std::size_t before = terminal.output().size();
    renderer.present(frame);
    EXPECT_EQ(terminal.output().size(), before);

    frame.text(0, 1, "second", {});
    renderer.present(frame);
    EXPECT_EQ(terminal.output().substr(before).find("first"), std::string::npos);
    EXPECT_EQ(terminal.screen().text(), "first\nsecond\n");

    before = terminal.output().size();
    renderer.invalidate();
    renderer.present(frame);
    EXPECT_NE(terminal.output().substr(before).find("\x1b[2J"), std::string::npos);
    EXPECT_NE(terminal.output().substr(before).find("first"), std::string::npos);
}
