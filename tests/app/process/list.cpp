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
##  @file list.cpp

File Description:
##  Unit tests of the list of processes and of their trees
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/process/Command.hpp"
#include "x/app/process/list.hpp"
#include "x/app/system.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <chrono>
#include <thread>

using namespace std::chrono_literals;

// A shell with two children, waited for until the system shows them
static std::vector<x::app::ProcessInfo> tree_of(const long long pid, const std::size_t size)
{
    std::vector<x::app::ProcessInfo> tree = x::app::process_tree(pid);

    for (int i = 0; i < 500 && tree.size() < size; ++i) {
        std::this_thread::sleep_for(10ms);
        tree = x::app::process_tree(pid);
    }
    return tree;
}

static bool listed(const long long pid)
{
    const std::vector<x::app::ProcessInfo> all = x::app::processes();

    return std::ranges::find(all, pid, &x::app::ProcessInfo::pid) != all.end();
}

static bool wait_gone(const long long pid)
{
    for (int i = 0; i < 500 && listed(pid); ++i)
        std::this_thread::sleep_for(10ms);
    return !listed(pid);
}

/* ------------------------------- list ------------------------------- */

TEST(ProcessList, Itself)
{
    const std::vector<x::app::ProcessInfo> tree = x::app::process_tree(x::app::process_id());

    ASSERT_FALSE(tree.empty());
    EXPECT_EQ(tree.front().pid, x::app::process_id());
    EXPECT_FALSE(tree.front().name.empty());
    EXPECT_GT(tree.front().memory, 0U);
    EXPECT_LE(tree.front().started, std::chrono::system_clock::now() + 2s);
}

TEST(ProcessList, NoSuchProcess)
{
    EXPECT_TRUE(x::app::process_tree(999999999).empty());
    EXPECT_TRUE(x::app::ancestors(999999999).empty());
    EXPECT_FALSE(x::app::stop_tree(999999999));
    EXPECT_FALSE(x::app::pause_tree(999999999));
    EXPECT_FALSE(x::app::resume_tree(999999999));
}

// Only the harmless order: were the guard broken, the session running the tests would not be touched
TEST(ProcessList, SystemProcessesNeverTouched)
{
    EXPECT_FALSE(x::app::resume_tree(0));
    EXPECT_FALSE(x::app::resume_tree(1));
    EXPECT_FALSE(x::app::resume_tree(-1));
}

#ifndef _WIN32

    TEST(ProcessList, TreeAndAncestors)
    {
        x::app::Command shell("sh", {"-c", "sleep 30 & sleep 30 & wait"}, {.tree = true});
        const std::vector<x::app::ProcessInfo> tree = tree_of(shell.pid(), 3);

        ASSERT_EQ(tree.size(), 3U);
        EXPECT_EQ(tree.front().pid, shell.pid());
        EXPECT_EQ(tree.front().parent, x::app::process_id());

        const std::vector<x::app::ProcessInfo> parents = x::app::ancestors(tree.back().pid);
        ASSERT_GE(parents.size(), 2U);
        EXPECT_EQ(parents[0].pid, shell.pid());
        EXPECT_EQ(parents[1].pid, x::app::process_id());
        shell.killTree();
    }

    TEST(ProcessList, PauseResumeStop)
    {
        x::app::Command shell("sh", {"-c", "sleep 30 & sleep 30 & wait"}, {.tree = true});
        const std::vector<x::app::ProcessInfo> tree = tree_of(shell.pid(), 3);

        ASSERT_EQ(tree.size(), 3U);
        EXPECT_TRUE(x::app::pause_tree(shell.pid()));
        EXPECT_TRUE(shell.running());
        EXPECT_TRUE(x::app::resume_tree(shell.pid()));
        EXPECT_TRUE(x::app::stop_tree(shell.pid(), true));
        EXPECT_EQ(shell.wait(), -1);
        EXPECT_TRUE(wait_gone(tree[1].pid));
        EXPECT_TRUE(wait_gone(tree[2].pid));
    }

#endif
