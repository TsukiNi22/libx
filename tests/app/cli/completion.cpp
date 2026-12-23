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
##  @file completion.cpp

File Description:
##  Unit tests of completion
\**************************************************************/

#define _Arguments
#include <utils/utils.hpp>
#include "x/app/cli/completion.hpp"
#include "x/app/doctor/Doctor.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include "x/app/cli/common.hpp"
#include <gtest/gtest.h>
#include <cstdlib>

static const x::app::Completion DEMO = {"demo", {"paths", "service"}, {{"port", {"80", "443"}}}};

// An ArgParser can't be copied nor moved: built where its script is made
static std::string demo_script(const x::app::Shell shell)
{
    utils::arguments::ArgParser parser("demo");

    parser.setFlag("port", {"p", "", "port", ""}, {{"port", true, utils::arguments::defaultInt32ParsingHook}}, "Port [1; 2] of 'the' $server");
    x::app::add_common_flags(parser, x::app::CommonFlag::Tty | x::app::CommonFlag::Completion);
    return x::app::completion_script(shell, parser, DEMO);
}

/* ------------------------------- completion ------------------------------- */

TEST(completion, Shells)
{
    EXPECT_EQ(x::app::shell_named("bash"), x::app::Shell::Bash);
    EXPECT_EQ(x::app::shell_named("fish"), x::app::Shell::Fish);
    EXPECT_EQ(x::app::shell_named("cmd"), std::nullopt);
}

TEST(completion, Content)
{
    const std::string bash = demo_script(x::app::Shell::Bash);
    const std::string zsh = demo_script(x::app::Shell::Zsh);
    const std::string fish = demo_script(x::app::Shell::Fish);

    EXPECT_NE(bash.find("--completion) COMPREPLY=($(compgen -W \"bash zsh fish\""), std::string::npos);
    EXPECT_NE(bash.find("complete -o default -F _demo demo"), std::string::npos);
    EXPECT_TRUE(zsh.starts_with("#compdef demo\n"));
    EXPECT_NE(zsh.find("'--port[Port 1 2 of the server]:value:(80 443)'"), std::string::npos);
    EXPECT_NE(fish.find("complete -c demo -l tty -d 'Terminal interface'"), std::string::npos);
    EXPECT_NE(fish.find("-n __fish_use_subcommand -a 'paths service'"), std::string::npos);
}

// The scripts load in the shells that are installed
TEST(completion, LoadsInTheShells)
{
    x::testkit::Sandbox sandbox;
    const std::vector<std::tuple<std::string, x::app::Shell, std::string>> shells = {
        {"bash", x::app::Shell::Bash, " -n "},
        {"zsh", x::app::Shell::Zsh, " -n "},
        {"fish", x::app::Shell::Fish, " --no-execute "},
    };

    for (const auto &[name, shell, check]: shells) {
        const std::optional<std::filesystem::path> program = x::app::find_program(name);
        if (!program.has_value()) continue;
        x::app::write_file(sandbox.path("script"), demo_script(shell));
        EXPECT_EQ(std::system((program->string() + check + sandbox.path("script").string()).c_str()), 0) << name;
    }
}

#ifndef _WIN32

    TEST(completion, BashProposes)
    {
        x::testkit::Sandbox sandbox;
        const std::optional<std::filesystem::path> bash = x::app::find_program("bash");

        if (!bash.has_value()) GTEST_SKIP() << "no bash";
        x::app::write_file(sandbox.path("script"), demo_script(x::app::Shell::Bash)
            + "COMP_WORDS=(demo --po); COMP_CWORD=1; _demo; echo \"${COMPREPLY[@]}\"\n"
            + "COMP_WORDS=(demo --port ''); COMP_CWORD=2; _demo; echo \"${COMPREPLY[@]}\"\n");
        const std::string command = bash->string() + " " + sandbox.path("script").string() + " > " + sandbox.path("out").string();

        ASSERT_EQ(std::system(command.c_str()), 0);
        EXPECT_EQ(x::app::read_file(sandbox.path("out")), "--port\n80 443\n");
    }

#endif
