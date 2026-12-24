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
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <functional>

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

    TEST(Privilege, FixedTools)
    {
        x::testkit::Sandbox sandbox;
        x::testkit::FakeElevation fake(sandbox);
        const std::function<std::vector<std::string>(const std::filesystem::path&)> with = [](const std::filesystem::path& sudo) {
            x::app::ElevationOptions options;

            options.sudo = sudo;
            return x::app::privileged_command({"sh", "-c", "true"}, x::app::Elevation::Askpass, options);
        };

        // Of root and writable by it alone: used, whatever the PATH holds
        EXPECT_EQ(with("/usr/bin/env").front(), std::filesystem::canonical("/usr/bin/env").string());
        EXPECT_THROW((void)with("usr/bin/env"), utils::exception::ErrorException);
        EXPECT_THROW((void)with("/tmp"), utils::exception::ErrorException);
        EXPECT_THROW((void)with("/nonexistent/sudo"), utils::exception::ErrorException);
        if (!x::app::is_elevated())
            EXPECT_THROW((void)with(sandbox.path("elevation") / "sudo"), utils::exception::ErrorException);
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

/* ------------------------- password given -------------------------- */

#ifndef _WIN32

    // A "sudo -S -k -p <prompt> --" that wants "open sesame", three times at most
    static void fake_sudo(x::testkit::Sandbox& sandbox)
    {
        const std::filesystem::path file = sandbox.path("bin/sudo");

        x::app::write_file(file,
            "#!/bin/sh\n"
            "[ \"$1 $2 $3\" = '-S -k -p' ] || exit 2\n"
            "prompt=$4\n"
            "shift 5\n"
            "for try in 1 2 3; do\n"
            "    printf '%s' \"$prompt\" >&2\n"
            "    IFS= read -r word || { echo 'sudo: no password was provided' >&2; exit 1; }\n"
            "    [ \"$word\" = 'open sesame' ] && exec \"$@\"\n"
            "    echo 'Sorry, try again.' >&2\n"
            "done\n"
            "exit 1\n");
        std::filesystem::permissions(file, std::filesystem::perms::owner_exec, std::filesystem::perm_options::add);
        sandbox.set("PATH", sandbox.path("bin").string() + ":/usr/bin:/bin");
    }

    // The words given one after the other, then given up
    static x::app::ElevationOptions giving(std::vector<std::string> words, std::vector<int>& asked)
    {
        x::app::ElevationOptions options;

        options.password = [words, &asked](const int attempt) -> std::optional<x::app::Secret> {
            asked.push_back(attempt);
            if (static_cast<std::size_t>(attempt) >= words.size()) return std::nullopt;
            std::string word = words[static_cast<std::size_t>(attempt)];
            return x::app::Secret::take(word);
        };
        return options;
    }

    TEST(PrivilegePassword, Accepted)
    {
        if (x::app::is_elevated()) GTEST_SKIP() << "already root";
        x::testkit::Sandbox sandbox;
        std::vector<int> asked;
        std::vector<std::string> lines;

        fake_sudo(sandbox);
        const x::app::PrivilegedResult result = x::app::run_privileged({"sh", "-c", "echo done; exit 3"}, giving({"wrong", "open sesame"}, asked),
            [&lines](std::string_view line) {lines.emplace_back(line);});
        EXPECT_EQ(result.code, 3);
        EXPECT_FALSE(result.refused);
        EXPECT_EQ(asked, (std::vector<int>{0, 1}));
        EXPECT_EQ(result.output, "done\n"); // of the last attempt
        EXPECT_EQ(lines, (std::vector<std::string>{"Sorry, try again.", "done"}));
    }

    TEST(PrivilegePassword, Refused)
    {
        if (x::app::is_elevated()) GTEST_SKIP() << "already root";
        x::testkit::Sandbox sandbox;
        std::vector<int> asked;

        fake_sudo(sandbox);
        x::app::ElevationOptions options = giving({"one", "two", "three"}, asked);
        options.attempts = 2;
        EXPECT_TRUE(x::app::run_privileged({"sh", "-c", "true"}, options).refused);
        EXPECT_EQ(asked, (std::vector<int>{0, 1}));

        asked.clear();
        EXPECT_TRUE(x::app::run_privileged({"sh", "-c", "true"}, giving({}, asked)).refused); // given up
        EXPECT_EQ(asked, std::vector<int>{0});
    }

    TEST(PrivilegePassword, NotReadable)
    {
        if (x::app::is_elevated()) GTEST_SKIP() << "already root";
        x::testkit::Sandbox sandbox;
        std::vector<int> asked;

        fake_sudo(sandbox);
        EXPECT_THROW((void)x::app::run_privileged({"sh", "-c", "true"}, giving({"two\nlines"}, asked)), utils::exception::IException);
        EXPECT_THROW((void)x::app::run_privileged({"sh", "-c", "true"}, x::app::ElevationOptions{}), utils::exception::IException);
    }

#endif
