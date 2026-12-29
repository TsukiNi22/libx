/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file Table.cpp

File Description:
##  Unit tests of the table of commands
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/complete/Table.hpp>
#include <gtest/gtest.h>
#include <algorithm>
#include <string>
#include <array>

/* ------------------------------- CommandTable ------------------------------- */

TEST(complete_table, ReadsOptionsSubcommandsAndArguments)
{
    x::term::CommandTable table;

    table.parse("# comment\n[tool] does things\n-a --all | every one\n!-f --force | no question\n"
        "-o=file | output\n--color[=text] | colours\n> add file... | stage\n!> wipe | remove all\n= host user...\n");

    const x::term::CommandSpec* tool = table.find("tool");
    ASSERT_NE(tool, nullptr);
    EXPECT_EQ(tool->description, "does things");
    ASSERT_EQ(tool->options.size(), 4u);
    EXPECT_EQ(tool->options[0].names, (std::vector<std::string>{"-a", "--all"}));
    EXPECT_EQ(tool->options[0].value, x::term::ArgKind::None);
    EXPECT_TRUE(tool->options[1].destructive);
    EXPECT_EQ(tool->options[2].value, x::term::ArgKind::File);
    EXPECT_TRUE(tool->options[3].optional);
    ASSERT_EQ(tool->subcommands.size(), 2u);
    EXPECT_TRUE(tool->subcommands[0].repeats);
    EXPECT_TRUE(tool->subcommands[1].destructive);
    EXPECT_EQ(tool->arguments, (std::vector<x::term::ArgKind>{x::term::ArgKind::Host, x::term::ArgKind::User}));
    EXPECT_TRUE(tool->repeats);
}

TEST(complete_table, ABadLineIsRefused)
{
    for (const char* text: {"-a | option before any command\n", "[c] d\n-a=nothing | unknown kind\n",
            "[c] d\nwhat is this\n", "[] no name\n"}) {
        x::term::CommandTable table;

        EXPECT_ANY_THROW(table.parse(text)) << text;
    }
}

TEST(complete_table, CommonCommandsAreThere)
{
    const x::term::CommandTable& table = x::term::common_commands();

    for (const char* name: {"cd", "ls", "rm", "cp", "mv", "cat", "grep", "find", "sed", "awk", "tar", "zip", "ssh", "scp",
            "rsync", "git", "systemctl", "journalctl", "ps", "kill", "ip", "ping", "curl", "wget", "dnf", "apt", "pacman",
            "zypper", "apk", "docker", "podman", "chmod", "chown", "df", "du", "mount", "sudo", "make", "cmake"}) {
        ASSERT_NE(table.find(name), nullptr) << name;
        EXPECT_FALSE(table.find(name)->description.empty()) << name;
    }
    EXPECT_GT(table.names().size(), 100u);
    for (const std::string& name: table.names())
        EXPECT_EQ(name.find(' '), std::string::npos) << name;
}

TEST(complete_table, FlagsAreWellFormedAndDescribed)
{
    const x::term::CommandTable& table = x::term::common_commands();

    for (const std::string& name: table.names()) {
        for (const x::term::CommandOption& option: table.find(name)->options) {
            EXPECT_FALSE(option.description.empty()) << name;
            for (const std::string& flag: option.names)
                EXPECT_TRUE(flag.size() > 1 && (flag.front() == '-' || flag.front() == '+')) << name << " " << flag;
        }
    }
}
