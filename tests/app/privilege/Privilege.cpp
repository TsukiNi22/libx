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
##  @file Privilege.cpp

File Description:
##  Unit tests of Privilege
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/privilege/Privilege.hpp"
#include "x/testkit/FakeElevation.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <filesystem>

TEST(Privilege, ShownCommand)
{
    EXPECT_EQ(x::app::shown_command({"/usr/bin/dnf", "install", "-y", "tailscale"}), "/usr/bin/dnf install -y tailscale");
    EXPECT_EQ(x::app::shown_command({"rm", "a b", "it's", ""}), "rm 'a b' 'it'\\''s' ''");
}

TEST(Privilege, RefusedCommands)
{
    EXPECT_THROW((void)x::app::privileged_command({}, x::app::Elevation::None), utils::exception::ErrorException);
    EXPECT_THROW((void)x::app::privileged_command({"/bin/true", "a\nb"}, x::app::Elevation::None), utils::exception::ErrorException);
    EXPECT_THROW((void)x::app::privileged_command({"no-such-program-of-libx"}, x::app::Elevation::None), utils::exception::ErrorException);
}

#ifndef _WIN32 // the fake tools are shell scripts

    TEST(Privilege, ProgramByItsAbsolutePath)
    {
        x::testkit::Sandbox sandbox;
        x::testkit::FakeElevation fake(sandbox);
        const std::vector<std::string> command = x::app::privileged_command({"sh", "-c", "true"}, x::app::Elevation::Askpass);

        ASSERT_EQ(command.size(), 6U);
        EXPECT_EQ(command[0], (sandbox.path("elevation") / "sudo").string());
        EXPECT_EQ(command[1], "-A");
        EXPECT_TRUE(std::filesystem::path(command[3]).is_absolute());
    }

    TEST(Privilege, RunWithItsOutput)
    {
        x::testkit::Sandbox sandbox;
        x::testkit::FakeElevation fake(sandbox);
        std::vector<std::string> lines;
        const x::app::OutputLine line = [&lines](std::string_view text) {lines.emplace_back(text);};
        const x::app::PrivilegedResult result = x::app::run_privileged({"sh", "-c", "echo one; echo two >&2; printf end; exit 3"},
            x::app::Elevation::Pkexec, line);

        EXPECT_EQ(result.code, 3);
        EXPECT_FALSE(result.refused);
        EXPECT_EQ(result.output, "one\ntwo\nend");
        EXPECT_EQ(lines, (std::vector<std::string>{"one", "two", "end"}));
        ASSERT_EQ(fake.calls().size(), 1U);
        EXPECT_TRUE(fake.calls()[0].starts_with("pkexec "));
    }

    TEST(Privilege, Refused)
    {
        x::testkit::Sandbox sandbox;
        x::testkit::FakeElevation fake(sandbox);

        fake.refuse(true);
        EXPECT_TRUE(x::app::run_privileged({"sh", "-c", "true"}, x::app::Elevation::Pkexec).refused);
        EXPECT_TRUE(x::app::run_privileged({"sh", "-c", "true"}, x::app::Elevation::Askpass).refused);
        fake.refuse(false);
        EXPECT_EQ(x::app::run_privileged({"sh", "-c", "true"}, x::app::Elevation::Sudo).code, 0);
    }

    TEST(Privilege, SudoWithoutPrompt)
    {
        x::testkit::Sandbox sandbox;
        x::testkit::FakeElevation fake(sandbox);
        const std::vector<std::string> command = x::app::privileged_command({"sh", "-c", "true"}, x::app::Elevation::SudoNoPrompt);

        ASSERT_EQ(command.size(), 6U);
        EXPECT_EQ(command[1], "-n"); // never asks
        EXPECT_EQ(command[2], "--");
        EXPECT_EQ(x::app::run_privileged({"sh", "-c", "exit 4"}, x::app::Elevation::SudoNoPrompt).code, 4);
        fake.refuse(true);
        EXPECT_TRUE(x::app::run_privileged({"sh", "-c", "true"}, x::app::Elevation::SudoNoPrompt).refused);
        for (const std::string& call: fake.calls()) // nothing else was tried after the refusal
            EXPECT_TRUE(call.starts_with("sudo -n -- ")) << call;
        EXPECT_EQ(fake.calls().size(), 2U);
        sandbox.set("SUDO_ASKPASS", "/bin/false");
        EXPECT_NE(x::app::find_elevation(), x::app::Elevation::SudoNoPrompt);
    }

    TEST(Privilege, Elevation)
    {
        x::testkit::Sandbox sandbox;
        x::testkit::FakeElevation fake(sandbox);

        if (x::app::is_elevated()) {
            EXPECT_EQ(x::app::find_elevation(), x::app::Elevation::None);
            return;
        }
        sandbox.set("SUDO_ASKPASS", "/bin/false");
        EXPECT_EQ(x::app::find_elevation(), x::app::Elevation::Askpass);
        sandbox.unset("SUDO_ASKPASS");
        sandbox.set("DISPLAY", ":0");
        EXPECT_EQ(x::app::find_elevation(), x::app::Elevation::Pkexec);
    }

#endif
