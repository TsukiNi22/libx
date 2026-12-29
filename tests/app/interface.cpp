/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file interface.cpp

File Description:
##  Tests of the choice of the interface
\**************************************************************/

#define _Attribute
#define _Arguments
#include <utils/utils.hpp>
#include "x/app/interface.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Interface ------------------------------- */

static constexpr x::app::Launch IN_TERMINAL = {.terminal = true, .display = true};
static constexpr x::app::Launch FROM_ICON = {.terminal = false, .display = true};
static constexpr x::app::Launch OVER_SSH = {.terminal = true, .display = false};
static constexpr x::app::Launch IN_SERVICE = {.terminal = false, .display = false};
static constexpr x::app::Interface AUTO = x::app::Interface::Auto;
static constexpr x::app::Interface TTY = x::app::Interface::Tty;
static constexpr x::app::Interface GUI = x::app::Interface::Gui;

TEST(Interface, ByTheWayItWasStarted)
{
    EXPECT_EQ(x::app::choose_interface(AUTO, AUTO, IN_TERMINAL).interface, TTY);
    EXPECT_EQ(x::app::choose_interface(AUTO, AUTO, FROM_ICON).interface, GUI);
    EXPECT_EQ(x::app::choose_interface(AUTO, AUTO, OVER_SSH).interface, TTY);

    const x::app::Chosen service = x::app::choose_interface(AUTO, AUTO, IN_SERVICE);

    EXPECT_FALSE(service.interface.has_value());
    EXPECT_FALSE(service.notice.empty());
}

TEST(Interface, FlagThenSettingWin)
{
    EXPECT_EQ(x::app::choose_interface(GUI, TTY, IN_TERMINAL).interface, GUI);
    EXPECT_EQ(x::app::choose_interface(TTY, GUI, FROM_ICON).interface, TTY);
    EXPECT_EQ(x::app::choose_interface(AUTO, GUI, IN_TERMINAL).interface, GUI);
    EXPECT_TRUE(x::app::choose_interface(AUTO, AUTO, IN_TERMINAL).notice.empty());
}

TEST(Interface, TheOtherOneWhenItCannotStart)
{
    const x::app::Chosen no_window = x::app::choose_interface(AUTO, GUI, IN_TERMINAL, {.gui = false});
    const x::app::Chosen no_display = x::app::choose_interface(GUI, AUTO, OVER_SSH);
    const x::app::Chosen no_terminal = x::app::choose_interface(AUTO, TTY, FROM_ICON);

    EXPECT_EQ(no_window.interface, TTY);
    EXPECT_FALSE(no_window.notice.empty());
    EXPECT_EQ(no_display.interface, TTY);
    EXPECT_EQ(no_terminal.interface, GUI);
    EXPECT_FALSE(x::app::choose_interface(AUTO, AUTO, FROM_ICON, {.gui = false}).interface.has_value());
    EXPECT_FALSE(x::app::choose_interface(GUI, AUTO, IN_SERVICE).interface.has_value());
}

TEST(Interface, Names)
{
    for (const x::app::Interface interface: {AUTO, TTY, GUI, x::app::Interface::Web})
        EXPECT_EQ(x::app::interface_named(x::app::interface_name(interface)), interface);
    EXPECT_FALSE(x::app::interface_named("window").has_value());
}

TEST(Interface, OfTheProcess)
{
    // A test run has no terminal on a runner and may have one on a desk: only the display is certain
    EXPECT_EQ(x::app::process_launch().display, x::app::choose_interface(GUI, AUTO, x::app::process_launch()).interface == GUI);
}
