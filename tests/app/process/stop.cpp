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
##  @file stop.cpp

File Description:
##  Unit tests of the wait for a request to stop
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/process/stop.hpp"
#include <gtest/gtest.h>
#include <csignal>
#include <chrono>
#include <thread>

using namespace std::chrono_literals;

/* ------------------------------- stop ------------------------------- */

TEST(Stop, AskedByTheProgram)
{
    x::app::catch_stop();
    EXPECT_FALSE(x::app::wait_stop(0ms));
    EXPECT_FALSE(x::app::wait_stop(20ms));
    x::app::request_stop();
    x::app::request_stop(); // twice is still one request
    EXPECT_TRUE(x::app::wait_stop(0ms));
    EXPECT_TRUE(x::app::wait_stop());
    x::app::catch_stop(); // forgotten
    EXPECT_FALSE(x::app::wait_stop(0ms));
}

TEST(Stop, FromAnotherThread)
{
    x::app::catch_stop();
    const std::jthread asker([] {std::this_thread::sleep_for(30ms); x::app::request_stop();});

    EXPECT_TRUE(x::app::wait_stop(5s));
    x::app::catch_stop();
}

TEST(Stop, Signal)
{
    #ifdef _WIN32
        GTEST_SKIP() << "POSIX signals";
    #else
        x::app::catch_stop();
        ASSERT_EQ(std::raise(SIGTERM), 0); // caught once: the program goes on
        EXPECT_TRUE(x::app::wait_stop(1s));
        x::app::catch_stop(); // caught again after it
        ASSERT_EQ(std::raise(SIGTERM), 0);
        EXPECT_TRUE(x::app::wait_stop(1s));
        std::signal(SIGINT, SIG_DFL);
        std::signal(SIGTERM, SIG_DFL);
        x::app::catch_stop();
    #endif
}

TEST(Stop, TerminalClosed)
{
    #ifdef _WIN32
        GTEST_SKIP() << "POSIX signals";
    #else
        std::signal(SIGHUP, SIG_DFL); // the tests may run under nohup
        x::app::catch_stop();
        ASSERT_EQ(std::raise(SIGHUP), 0);
        EXPECT_TRUE(x::app::wait_stop(1s));
        ASSERT_EQ(std::raise(SIGHUP), 0); // sent twice by a closed terminal: still a request
        std::signal(SIGHUP, SIG_IGN);
        x::app::catch_stop();
        ASSERT_EQ(std::raise(SIGHUP), 0);
        EXPECT_FALSE(x::app::wait_stop(20ms)); // stays ignored
        std::signal(SIGHUP, SIG_DFL);
        x::app::catch_stop();
    #endif
}

TEST(Stop, SecondIgnored)
{
    #ifdef _WIN32
        GTEST_SKIP() << "POSIX signals";
    #else
        x::app::catch_stop(x::app::Repeat::Ignored);
        ASSERT_EQ(std::raise(SIGTERM), 0);
        ASSERT_EQ(std::raise(SIGTERM), 0); // the program goes on
        ASSERT_EQ(std::raise(SIGINT), 0);
        EXPECT_TRUE(x::app::wait_stop(1s));
        std::signal(SIGINT, SIG_DFL);
        std::signal(SIGTERM, SIG_DFL);
        x::app::catch_stop();
    #endif
}
