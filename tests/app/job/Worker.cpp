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
##  @file Worker.cpp

File Description:
##  Unit tests of Worker and Backlog
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/job/Worker.hpp"
#include <gtest/gtest.h>
#include <stdexcept>
#include <cstddef>
#include <atomic>
#include <chrono>
#include <limits>
#include <thread>
#include <vector>
#include <string>

using namespace std::chrono_literals;

/* ------------------------------- Backlog ------------------------------- */

TEST(Backlog, Bounded)
{
    x::app::Backlog backlog(100);

    EXPECT_TRUE(backlog.add(60));
    EXPECT_TRUE(backlog.add(40));
    EXPECT_FALSE(backlog.add(1));
    EXPECT_FALSE(backlog.add(std::numeric_limits<std::size_t>::max())); // no wrap around
    EXPECT_EQ(backlog.bytes(), 100U);
    backlog.done(60);
    EXPECT_FALSE(backlog.add(61));
    EXPECT_TRUE(backlog.add(60));
}

TEST(Backlog, ManySenders)
{
    x::app::Backlog backlog(1000);
    std::atomic<int> accepted = 0;
    {
        std::vector<std::jthread> senders; // xstyle: ignore LU-THREADS (concurrent senders are what is tested)
        for (int i = 0; i < 8; i++)
            senders.emplace_back([&] {
                for (int n = 0; n < 500; n++)
                    if (backlog.add(1)) accepted++;
            });
    }

    EXPECT_EQ(accepted.load(), 1000);
    EXPECT_EQ(backlog.bytes(), 1000U);
}

/* ------------------------------- Worker ------------------------------- */

TEST(Worker, InOrderOneAtATime)
{
    x::app::Worker worker;
    std::vector<int> done;

    for (int i = 0; i < 100; i++)
        worker.post([&done, i] {done.push_back(i);});
    worker.wait();
    ASSERT_EQ(done.size(), 100U);
    for (int i = 0; i < 100; i++)
        EXPECT_EQ(done[i], i);
    worker.wait(); // nothing left
}

TEST(Worker, FailedTask)
{
    std::vector<std::string> messages;
    x::app::Worker worker([&messages](const std::string& message) {messages.push_back(message);});
    bool after = false;

    worker.post([] {throw std::runtime_error("broken");}); // xstyle: ignore LU-EXCEPTION (a task which throws outside libutils)
    worker.post([&after] {after = true;});
    worker.wait();
    EXPECT_EQ(messages, std::vector<std::string>{"broken"});
    EXPECT_TRUE(after);
}

TEST(Worker, WhatIsLeftRunsAtTheEnd)
{
    std::atomic<int> done = 0;
    {
        x::app::Worker worker;
        worker.post([] {std::this_thread::sleep_for(30ms);});
        for (int i = 0; i < 10; i++)
            worker.post([&done] {done++;});
    }

    EXPECT_EQ(done.load(), 10);
}
