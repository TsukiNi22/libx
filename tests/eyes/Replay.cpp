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
##  @file Replay.cpp

File Description:
##  Unit tests of Replay
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/eyes/replay/Replay.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <string>

/* ------------------------------- Replay ------------------------------- */

_nodiscard static x::desktop::Image picture(void)
{
    return {2, 2, std::vector<std::uint8_t>(16, 255)};
}

TEST(Replay, AddAndRead)
{
    x::testkit::Sandbox sandbox;
    x::eyes::Replay replay(sandbox.path("replay"));
    const x::desktop::Image image = picture();

    EXPECT_TRUE(replay.steps().empty());
    replay.add({.kind = "open", .target = "https://example.org/"});
    replay.add({.at = 42, .kind = "type", .target = "input:1", .text = "two\nlines"}, &image);

    const std::vector<x::eyes::Step> steps = x::eyes::Replay(sandbox.path("replay")).steps();

    ASSERT_EQ(steps.size(), 2u);
    EXPECT_GT(steps[0].at, 0);
    EXPECT_TRUE(steps[0].image.empty());
    EXPECT_EQ(steps[1].at, 42);
    EXPECT_EQ(steps[1].text, "two\nlines");
    EXPECT_TRUE(std::filesystem::exists(sandbox.path("replay") / steps[1].image));
}

TEST(Replay, BrokenLines)
{
    x::testkit::Sandbox sandbox;

    x::app::write_file(sandbox.path("replay") / "steps.jsonl", "{\"kind\":\"a\"}\nnot json\n{\"kind\":12}\n{\"kind\":\"b\"");
    ASSERT_EQ(x::eyes::Replay(sandbox.path("replay")).steps().size(), 1u);
}

TEST(Replay, Trim)
{
    x::testkit::Sandbox sandbox;
    x::eyes::Replay replay(sandbox.path("replay"));
    const x::desktop::Image image = picture();

    replay.add({.at = 1000, .kind = "old"}, &image); // 1970
    replay.add({.kind = "new"}, &image);
    x::app::write_file(sandbox.path("replay") / "mine.png", "kept");
    x::eyes::Replay::trim(sandbox.path("replay"), 1, 1024 * 1024);

    std::vector<x::eyes::Step> steps = replay.steps();

    ASSERT_EQ(steps.size(), 2u);
    EXPECT_TRUE(steps[0].image.empty());
    EXPECT_FALSE(steps[1].image.empty());

    x::eyes::Replay::trim(sandbox.path("replay"), 1, 0);
    steps = replay.steps();
    ASSERT_EQ(steps.size(), 2u); // the steps are kept
    EXPECT_TRUE(steps[1].image.empty());
    EXPECT_TRUE(std::filesystem::exists(sandbox.path("replay") / "mine.png"));
    x::eyes::Replay::trim(sandbox.path("none"), 1, 0); // no folder: nothing
}
