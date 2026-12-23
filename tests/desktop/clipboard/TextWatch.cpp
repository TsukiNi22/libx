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
##  @file TextWatch.cpp

File Description:
##  Unit tests of the TextWatch
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/clipboard/TextWatch.hpp"
#include <gtest/gtest.h>
#include <functional>
#include <optional>
#include <chrono>
#include <string>
#include <thread>
#include <vector>
#include <mutex>

using namespace std::chrono_literals;

// What the probe answers and what was told
struct Board {
    std::mutex lock;
    std::string text;
    int asked = 0;
    std::vector<std::string> told;

    void put(const std::string& value)
    {
        const std::lock_guard<std::mutex> guard(this->lock);
        this->text = value;
    }

    x::desktop::TextProbe probe(void)
    {
        return [this](void) -> std::optional<std::string> {
            const std::lock_guard<std::mutex> guard(this->lock);
            ++this->asked;
            return this->text;
        };
    }

    std::function<void(const std::string&)> changed(void)
    {
        return [this](const std::string& value) {
            const std::lock_guard<std::mutex> guard(this->lock);
            this->told.push_back(value);
        };
    }

    std::vector<std::string> heard(void)
    {
        const std::lock_guard<std::mutex> guard(this->lock);
        return this->told;
    }

    // The probe was asked twice more: what was put before has been seen
    bool settle(void)
    {
        int target = 0;
        {
            const std::lock_guard<std::mutex> guard(this->lock);
            target = this->asked + 2;
        }
        for (int i = 0; i < 2000; ++i) {
            {
                const std::lock_guard<std::mutex> guard(this->lock);
                if (this->asked >= target) return true;
            }
            std::this_thread::sleep_for(1ms);
        }
        return false;
    }
};

/* ------------------------------- TextWatch ------------------------------- */

TEST(TextWatch, TellsOnlyNewTexts)
{
    Board board;
    x::desktop::TextWatch watch;

    board.put("already there");
    watch.start(board.probe(), board.changed(), 2ms, 8);
    ASSERT_TRUE(board.settle());
    board.put("new");
    ASSERT_TRUE(board.settle());
    board.put("");
    ASSERT_TRUE(board.settle());
    board.put("far too long");
    ASSERT_TRUE(board.settle());
    watch.stop();
    EXPECT_EQ(board.heard(), std::vector<std::string>{"new"});
}

TEST(TextWatch, NeverTellsItsOwnText)
{
    Board board;
    x::desktop::TextWatch watch;

    watch.start(board.probe(), board.changed(), 2ms, 64);
    ASSERT_TRUE(board.settle());
    watch.wrote("mine");
    board.put("mine");
    ASSERT_TRUE(board.settle());
    board.put("other");
    ASSERT_TRUE(board.settle());
    board.put("mine"); // copied again by another program
    ASSERT_TRUE(board.settle());
    watch.stop();
    EXPECT_EQ(board.heard(), (std::vector<std::string>{"other", "mine"}));
}

TEST(TextWatch, StopAndEmptyCallbacks)
{
    Board board;
    x::desktop::TextWatch watch;

    watch.stop(); // nothing started
    watch.start(board.probe(), {}, 1ms, 8);
    watch.start({}, board.changed(), 1ms, 8);
    board.put("x");
    std::this_thread::sleep_for(10ms);
    EXPECT_TRUE(board.heard().empty());
}
