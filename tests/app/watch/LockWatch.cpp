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
##  @file LockWatch.cpp

File Description:
##  Unit tests of the watch of the locked screen
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/watch/LockWatch.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <condition_variable>
#include <gtest/gtest.h>
#include <chrono>
#include <mutex>

using namespace std::chrono_literals;

/* ------------------------------- lock ------------------------------- */

TEST(LockWatch, MadeAndGone)
{
    const x::app::LockWatch watch; // whatever this system tells

    (void)watch.locked();
}

#ifdef __linux__

    static void program(const x::testkit::Sandbox& sandbox, const std::string& name, const std::string& script)
    {
        const std::filesystem::path file = sandbox.path("bin/" + name);

        x::app::write_file(file, "#!/bin/sh\n" + script);
        std::filesystem::permissions(file, std::filesystem::perms::owner_exec, std::filesystem::perm_options::add);
    }

    TEST(LockWatch, NothingTells)
    {
        x::testkit::Sandbox sandbox;

        sandbox.set("PATH", sandbox.path("nothing").string());
        const x::app::LockWatch watch;
        EXPECT_EQ(watch.locked(), std::nullopt);
    }

    TEST(LockWatch, ToldByLogind)
    {
        x::testkit::Sandbox sandbox;
        std::vector<bool> told;
        std::condition_variable added;
        std::mutex lock;

        program(sandbox, "loginctl", "echo no\n");
        program(sandbox, "gdbus",
            "[ \"$2\" = --system ] || exit 0\n"
            "say() { sleep 0.2; echo \"$1\"; }\n"
            "session=/org/freedesktop/login1/session/_32\n"
            "other=/org/freedesktop/login1/session/_33\n"
            "changed=\"org.freedesktop.DBus.Properties.PropertiesChanged ('org.freedesktop.login1.Session',\"\n"
            "say 'The name org.freedesktop.login1 is owned by :1.5'\n"
            "say \"$other: $changed {'LockedHint': <true>}, @as [])\"\n"
            "say \"$session: $changed {'LockedHint': <true>}, @as [])\"\n"
            "say \"$session: org.freedesktop.login1.Session.Unlock ()\"\n"
            "say '/org/freedesktop/login1: org.freedesktop.login1.Manager.PrepareForSleep (true,)'\n"
            "say '/org/freedesktop/login1: org.freedesktop.login1.Manager.PrepareForSleep (false,)'\n"
            "exec sleep 30\n");
        sandbox.set("PATH", sandbox.path("bin").string() + ":/usr/bin:/bin");
        sandbox.set("XDG_SESSION_ID", "2");

        const x::app::LockWatch watch([&](const bool locked) {
            const std::lock_guard<std::mutex> held(lock);
            told.push_back(locked);
            added.notify_all();
        });
        EXPECT_EQ(watch.locked(), false);
        {
            std::unique_lock<std::mutex> held(lock);
            EXPECT_TRUE(added.wait_for(held, 10s, [&told] {return told.size() >= 4;}));
            EXPECT_EQ(told, (std::vector<bool>{true, false, true, false}));
        }
        EXPECT_EQ(watch.locked(), false);
    }

#endif
