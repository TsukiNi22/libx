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
##  @file open.cpp

File Description:
##  Unit tests of open_url and notify
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include "x/app/open.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <chrono>
#include <thread>
#include <string>

using namespace std::chrono_literals;

/* ------------------------------- open_url ------------------------------- */

TEST(Open, OnlyWebAddresses)
{
    for (const std::string url: {"", "file:///etc/passwd", "/bin/sh", "-h", "javascript:alert(1)", "HTTP:x", "ftp://host",
        "http://host/a b", "http://host/\n", "http://host/\x7f", " http://host"})
        EXPECT_THROW((void)x::app::open_url(url), utils::exception::IException) << url;
}

#ifdef __linux__ // the tools of the desktop are replaced by scripts

    // A program of the sandbox that notes its arguments, one a line
    static void fake_tool(x::testkit::Sandbox& sandbox, const std::string& name)
    {
        const std::filesystem::path tool = sandbox.path("tools") / name;

        x::app::write_file(tool, "#!/bin/sh\nfor word in \"$@\"; do printf '%s\\n' \"$word\"; done > \"" + sandbox.path(name + ".part").string()
            + "\"\n/bin/mv \"" + sandbox.path(name + ".part").string() + "\" \"" + sandbox.path(name + ".args").string() + "\"\n");
        std::filesystem::permissions(tool, std::filesystem::perms::owner_all);
        sandbox.set("PATH", sandbox.path("tools").string());
    }

    TEST(Open, AddressGivenAsItIs)
    {
        x::testkit::Sandbox sandbox;
        std::filesystem::create_directories(sandbox.path("tools"));
        sandbox.set("PATH", sandbox.path("tools").string());
        EXPECT_FALSE(x::app::open_url("https://host/")); // nothing to open it with

        fake_tool(sandbox, "xdg-open");
        EXPECT_TRUE(x::app::open_url("https://host/?a=$(reboot)&b=`id`;c"));
        for (int i = 0; i < 500 && !std::filesystem::exists(sandbox.path("xdg-open.args")); i++)
            std::this_thread::sleep_for(10ms);
        EXPECT_EQ(x::app::read_file(sandbox.path("xdg-open.args")), "https://host/?a=$(reboot)&b=`id`;c\n");
    }

    TEST(Open, Notification)
    {
        x::testkit::Sandbox sandbox;
        std::filesystem::create_directories(sandbox.path("tools"));
        sandbox.set("PATH", sandbox.path("tools").string());
        EXPECT_FALSE(x::app::notify("title", "text"));

        fake_tool(sandbox, "notify-send");
        EXPECT_TRUE(x::app::notify("--title", "<a href=x>&", "demo"));
        EXPECT_EQ(x::app::read_file(sandbox.path("notify-send.args")), "--app-name=demo\n--\n--title\n&lt;a href=x&gt;&amp;\n");
    }

#endif
