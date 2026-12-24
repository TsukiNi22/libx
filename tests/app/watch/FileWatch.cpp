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
##  @file FileWatch.cpp

File Description:
##  Unit tests of the watch of files and folders
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/app/watch/FileWatch.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <condition_variable>
#include <gtest/gtest.h>
#include <algorithm>
#include <fstream>
#include <chrono>
#include <thread>
#include <mutex>

using namespace std::chrono_literals;

// The changes told, waited for
class Told {
    private:
        std::vector<x::app::Change> _changes;
        std::condition_variable _new;
        std::mutex _lock;

    public:
        x::app::FileWatch::Handler handler(void)
        {
            return [this](const std::vector<x::app::Change>& changes) {
                const std::lock_guard<std::mutex> held(this->_lock);
                this->_changes.insert(this->_changes.end(), changes.begin(), changes.end());
                this->_new.notify_all();
            };
        }

        _nodiscard bool wait(const std::filesystem::path& path, const x::app::ChangeKind kind)
        {
            std::unique_lock<std::mutex> held(this->_lock);

            return this->_new.wait_for(held, 5s, [this, &path, kind] {
                return std::ranges::any_of(this->_changes, [&path, kind](const x::app::Change& change) {
                    return change.path == path && change.kind == kind;
                });
            });
        }

        void clear(void)
        {
            const std::lock_guard<std::mutex> held(this->_lock);
            this->_changes.clear();
        }

        _nodiscard std::size_t size(void)
        {
            const std::lock_guard<std::mutex> held(this->_lock);
            return this->_changes.size();
        }
};

static void append(const std::filesystem::path& file, const std::string& text)
{
    std::ofstream stream(file, std::ios::app);

    stream << text;
}

/* ------------------------------- watch ------------------------------- */

TEST(FileWatch, Folder)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path folder = sandbox.path("watched");
    Told told;

    std::filesystem::create_directories(folder);
    const x::app::FileWatch watch({folder}, false, told.handler(), 50ms);
    ASSERT_EQ(watch.error(), "");

    append(folder / "file", "one");
    EXPECT_TRUE(told.wait(folder / "file", x::app::ChangeKind::Created));
    told.clear();
    append(folder / "file", " two");
    EXPECT_TRUE(told.wait(folder / "file", x::app::ChangeKind::Modified));
    told.clear();
    std::filesystem::remove(folder / "file");
    EXPECT_TRUE(told.wait(folder / "file", x::app::ChangeKind::Removed));
}

TEST(FileWatch, NewSubfolders)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path folder = sandbox.path("watched");
    Told told;

    std::filesystem::create_directories(folder);
    const x::app::FileWatch watch({folder}, true, told.handler(), 50ms);
    ASSERT_EQ(watch.error(), "");

    std::filesystem::create_directories(folder / "a" / "b");
    EXPECT_TRUE(told.wait(folder / "a", x::app::ChangeKind::Created));
    std::this_thread::sleep_for(700ms); // the new folder is watched
    append(folder / "a" / "b" / "file", "one");
    EXPECT_TRUE(told.wait(folder / "a" / "b" / "file", x::app::ChangeKind::Created));
}

TEST(FileWatch, FileReplacedStaysWatched)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path("settings");
    Told told;

    x::app::write_file(file, "one");
    const x::app::FileWatch watch({file}, false, told.handler(), 50ms);
    ASSERT_EQ(watch.error(), "");

    for (const std::string& content: {std::string("second"), std::string("the third one")}) {
        x::app::write_file(file, content);
        EXPECT_TRUE(told.wait(file, x::app::ChangeKind::Modified));
        told.clear();
    }
    std::filesystem::remove(file);
    EXPECT_TRUE(told.wait(file, x::app::ChangeKind::Removed));
}

TEST(FileWatch, MissingPath)
{
    x::testkit::Sandbox sandbox;
    Told told;

    const x::app::FileWatch watch({sandbox.path("nothing"), sandbox.path()}, false, told.handler());
    EXPECT_NE(watch.error().find("nothing"), std::string::npos);
}

TEST(FileWatch, NoneAfterItsEnd)
{
    x::testkit::Sandbox sandbox;
    Told told;

    {
        const x::app::FileWatch watch({sandbox.path()}, false, told.handler(), 1ms);
    }
    append(sandbox.path("late"), "x");
    std::this_thread::sleep_for(100ms);
    EXPECT_EQ(told.size(), 0U);
}
