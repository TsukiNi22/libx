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
##  @file freeze.cpp

File Description:
##  Unit tests of the freeze of an injector, on the fake
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeInjector.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- Freeze ------------------------------- */

TEST(Freeze, ReleasesWhatIsHeld)
{
    x::testkit::FakeInjector injector;

    injector.key("ControlLeft", true);
    injector.mouseButton(x::desktop::MouseButton::Left, true);
    ASSERT_FALSE(injector.idle());

    EXPECT_TRUE(injector.freeze(true));
    EXPECT_TRUE(injector.frozen());
    EXPECT_TRUE(injector.idle());
}

TEST(Freeze, RefusesEverythingUntilLifted)
{
    x::testkit::FakeInjector injector;

    (void)injector.freeze(true);
    const std::vector<std::string> before = injector.journal();
    injector.mouseMove(1, 2);
    injector.mouseButton(x::desktop::MouseButton::Left, true);
    injector.mouseWheel(0, 120);
    injector.key("KeyA", true);
    injector.text("secret");
    EXPECT_EQ(injector.journal(), before);
    EXPECT_TRUE(injector.idle());

    (void)injector.freeze(false);
    injector.mouseMove(1, 2);
    EXPECT_EQ(injector.journal().size(), before.size() + 1);
}
