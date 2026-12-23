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
##  @file FakeInjector.cpp

File Description:
##  Unit tests of the FakeInjector
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeInjector.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- FakeInjector ------------------------------- */

TEST(FakeInjector, Journal)
{
    x::testkit::FakeInjector injector;

    injector.mouseMove(3, -4);
    injector.mouseButton(x::desktop::MouseButton::Left, true);
    injector.mouseButton(x::desktop::MouseButton::Left, false);
    injector.mouseWheel(0, 120);
    injector.key("KeyA", true);
    injector.key("KeyA", false);
    injector.text("é");
    EXPECT_EQ(injector.journal(), (std::vector<std::string>{"move 3 -4", "button 0 down", "button 0 up", "wheel 0 120", "key KeyA down", "key KeyA up", "text é"}));
    EXPECT_TRUE(injector.idle());
    EXPECT_EQ(injector.name(), "fake");
    EXPECT_EQ(injector.error(), "");
}

TEST(FakeInjector, ReleaseAll)
{
    x::testkit::FakeInjector injector;

    injector.key("ShiftLeft", true);
    injector.mouseButton(x::desktop::MouseButton::Right, true);
    EXPECT_FALSE(injector.idle());
    injector.releaseAll();
    EXPECT_TRUE(injector.idle());
    ASSERT_EQ(injector.journal().size(), 4u);
    EXPECT_EQ(injector.journal()[2], "key ShiftLeft up");
    EXPECT_EQ(injector.journal()[3], "button 2 up");
    injector.releaseAll();
    EXPECT_EQ(injector.journal().size(), 4u);
}
