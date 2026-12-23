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
##  @file SwayWindows.cpp

File Description:
##  Unit tests of the windows of Sway, against a fake compositor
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

static constexpr const char* SWAY_TREE = R"({"name": "root", "nodes": [
    {"name": "__i3", "nodes": [{"id": 1, "pid": 1, "name": "hidden"}]},
    {"name": "eDP-1", "nodes": [{"name": "1", "nodes": [
        {"id": 7, "pid": 100, "name": "Editor", "app_id": "editor", "rect": {"x": 0, "y": 30, "width": 800, "height": 600}}],
        "floating_nodes": [{"id": 9, "pid": 101, "name": "Old", "app_id": null, "window_properties": {"class": "XTerm"}}]}]}]})";

/* ------------------------------- SwayWindows ------------------------------- */

TEST(SwayWindows, ListsTheViews)
{
    x::testkit::Sandbox sandbox;
    x::testkit::FakeCompositor compositor(x::desktop::Compositor::Sway, sandbox.path("s"), [](const std::uint32_t type, const std::string&) {return std::string(type == 4 ? SWAY_TREE : "[]");});
    std::string error;
    const std::unique_ptr<x::desktop::IWindows> windows = x::desktop::create_windows({.session = compositor.session(), .shell = {}}, error);

    ASSERT_NE(windows, nullptr) << error;
    EXPECT_EQ(windows->name(), "sway");
    const std::vector<x::desktop::WindowInfo> list = windows->list();
    ASSERT_EQ(list.size(), 2u);
    EXPECT_EQ(list[0].id, 7u);
    EXPECT_EQ(list[0].title, "Editor");
    EXPECT_EQ(list[0].app, "editor");
    EXPECT_EQ(list[0].pid, 100);
    EXPECT_EQ(list[0].frame, (x::desktop::Rect{0, 30, 800, 600}));
    EXPECT_EQ(list[1].app, "XTerm");
}

TEST(SwayWindows, Commands)
{
    x::testkit::Sandbox sandbox;
    x::testkit::FakeCompositor compositor(x::desktop::Compositor::Sway, sandbox.path("s"), [](const std::uint32_t, const std::string&) {return std::string(R"([{"success": true}])");});
    std::string error;
    const std::unique_ptr<x::desktop::IWindows> windows = x::desktop::create_windows({.session = compositor.session(), .shell = {}}, error);

    ASSERT_NE(windows, nullptr) << error;
    EXPECT_TRUE(windows->activate(7));
    EXPECT_TRUE(windows->place(7, {10, 20, 300, 200}));
    EXPECT_TRUE(windows->close(7));
    EXPECT_EQ(compositor.requests(), (std::vector<std::string>{"[con_id=7] focus",
        "[con_id=7] floating enable, resize set 300 px 200 px, move absolute position 10 px 20 px", "[con_id=7] kill"}));
}

TEST(SwayWindows, RefusedAndGarbage)
{
    x::testkit::Sandbox sandbox;
    x::testkit::FakeCompositor compositor(x::desktop::Compositor::Sway, sandbox.path("s"), [](const std::uint32_t type, const std::string&) {return std::string(type == 4 ? "not json" : R"([{"success": false}])");});
    std::string error;
    const std::unique_ptr<x::desktop::IWindows> windows = x::desktop::create_windows({.session = compositor.session(), .shell = {}}, error);

    ASSERT_NE(windows, nullptr) << error;
    EXPECT_FALSE(windows->activate(1));
    EXPECT_TRUE(windows->list().empty());
}
