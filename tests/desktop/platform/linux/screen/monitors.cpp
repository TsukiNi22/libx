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
##  @file monitors.cpp

File Description:
##  Unit tests of the monitor lists of the compositors
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/screen/backends.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Monitors ------------------------------- */

TEST(Monitors, SwayActiveOutputs)
{
    const std::vector<x::desktop::Monitor> monitors = x::desktop::sway_monitors(R"([
        {"name": "DP-1", "active": true, "primary": true, "scale": 2.0, "rect": {"x": 0, "y": 0, "width": 1280, "height": 720}},
        {"name": "DP-2", "active": false, "rect": {"x": 0, "y": 0, "width": 0, "height": 0}}
    ])");

    ASSERT_EQ(monitors.size(), 1u);
    EXPECT_EQ(monitors[0].name, "DP-1");
    EXPECT_EQ(monitors[0].frame.width, 1280);
    EXPECT_DOUBLE_EQ(monitors[0].scale, 2.0);
}

TEST(Monitors, HyprlandSizeOfTheScaledAndTurnedOutput)
{
    const std::vector<x::desktop::Monitor> monitors = x::desktop::hyprland_monitors(R"([
        {"name": "eDP-1", "x": 100, "y": 0, "width": 2560, "height": 1440, "scale": 2.0, "transform": 1, "focused": true}
    ])");

    ASSERT_EQ(monitors.size(), 1u);
    EXPECT_EQ(monitors[0].frame.x, 100);
    EXPECT_EQ(monitors[0].frame.width, 720);
    EXPECT_EQ(monitors[0].frame.height, 1280);
}

TEST(Monitors, UnreadableAnswerGivesNone)
{
    EXPECT_TRUE(x::desktop::sway_monitors("not json").empty());
    EXPECT_TRUE(x::desktop::hyprland_monitors("{}").empty());
    EXPECT_TRUE(x::desktop::mutter_monitors({}).empty());
}
