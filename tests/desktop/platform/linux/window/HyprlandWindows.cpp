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
##  @file HyprlandWindows.cpp

File Description:
##  Unit tests of the windows of Hyprland, against a fake compositor
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeCompositor.hpp"
#include "x/desktop/window/IWindows.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>

static constexpr const char* HYPRLAND_CLIENTS = R"([
    {"address": "0xab", "mapped": true, "hidden": false, "title": "Editor", "class": "editor", "pid": 100, "at": [0, 30], "size": [800, 600]},
    {"address": "0xcd", "mapped": false, "title": "gone"},
    {"address": "0xef", "mapped": true, "hidden": true, "title": "hidden"}])";

/* ------------------------------- HyprlandWindows ------------------------------- */

TEST(HyprlandWindows, ListsTheClients)
{
    x::testkit::Sandbox sandbox;
    x::testkit::FakeCompositor compositor(x::desktop::Compositor::Hyprland, sandbox.path("s"), [](const std::uint32_t, const std::string&) {return std::string(HYPRLAND_CLIENTS);});
    std::string error;
    const std::unique_ptr<x::desktop::IWindows> windows = x::desktop::create_windows({.session = compositor.session(), .shell = {}}, error);

    ASSERT_NE(windows, nullptr) << error;
    EXPECT_EQ(windows->name(), "hyprland");
    const std::vector<x::desktop::WindowInfo> list = windows->list();
    ASSERT_EQ(list.size(), 1u);
    EXPECT_EQ(list[0].id, 0xabu);
    EXPECT_EQ(list[0].title, "Editor");
    EXPECT_EQ(list[0].frame, (x::desktop::Rect{0, 30, 800, 600}));
}

TEST(HyprlandWindows, Dispatch)
{
    x::testkit::Sandbox sandbox;
    x::testkit::FakeCompositor compositor(x::desktop::Compositor::Hyprland, sandbox.path("s"), [](const std::uint32_t, const std::string&) {return std::string("ok");});
    std::string error;
    const std::unique_ptr<x::desktop::IWindows> windows = x::desktop::create_windows({.session = compositor.session(), .shell = {}}, error);

    ASSERT_NE(windows, nullptr) << error;
    EXPECT_TRUE(windows->activate(0xab));
    EXPECT_TRUE(windows->place(0xab, {10, 20, 300, 200}));
    EXPECT_TRUE(windows->close(0xab));
    EXPECT_EQ(compositor.requests(), (std::vector<std::string>{"dispatch focuswindow address:0xab", "dispatch setfloating address:0xab",
        "dispatch resizewindowpixel exact 300 200,address:0xab", "dispatch movewindowpixel exact 10 20,address:0xab", "dispatch closewindow address:0xab"}));
}

TEST(HyprlandWindows, Refused)
{
    x::testkit::Sandbox sandbox;
    x::testkit::FakeCompositor compositor(x::desktop::Compositor::Hyprland, sandbox.path("s"), [](const std::uint32_t, const std::string&) {return std::string("Invalid dispatcher");});
    std::string error;
    const std::unique_ptr<x::desktop::IWindows> windows = x::desktop::create_windows({.session = compositor.session(), .shell = {}}, error);

    ASSERT_NE(windows, nullptr) << error;
    EXPECT_FALSE(windows->place(1, {0, 0, 10, 10}));
    EXPECT_EQ(compositor.requests().size(), 1u); // stops at the first refusal
    EXPECT_TRUE(windows->list().empty());
}
