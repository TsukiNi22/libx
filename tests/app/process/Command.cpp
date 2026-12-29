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
##  @file Command.cpp

File Description:
##  Unit tests of Command
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/process/Command.hpp"
#include "x/app/process/list.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <chrono>
#include <thread>

using namespace std::chrono_literals;

/* ------------------------------- Command ------------------------------- */

class CommandTest: public ::testing::Test {
    protected:
        void SetUp(void) override
        {
            #ifdef _WIN32
                GTEST_SKIP() << "POSIX shell";
            #endif
        }
};

TEST_F(CommandTest, OutputAndCode)
{
    const x::app::CommandResult result = x::app::run_command("sh", {"-c", "echo out; echo err >&2; exit 3"});

    EXPECT_EQ(result.code, 3);
    EXPECT_FALSE(result.timedOut);
    EXPECT_EQ(result.output, "out\nerr\n");
}

TEST_F(CommandTest, ErrorsLeftOut)
{
    const x::app::CommandResult result = x::app::run_command("sh", {"-c", "echo out; echo err >&2"}, {.errors = x::app::ErrorOutput::Inherited});

    EXPECT_EQ(result.output, "out\n");
}

TEST_F(CommandTest, InputNotThroughShell)
{
    EXPECT_EQ(x::app::run_command("cat", {}, {.input = "from input"}).output, "from input");
    EXPECT_EQ(x::app::run_command("echo", {"$HOME; ls"}).output, "$HOME; ls\n");
}

TEST_F(CommandTest, Limits)
{
    const x::app::CommandResult slow = x::app::run_command("sleep", {"5"}, {.timeout = 200ms});
    const x::app::CommandResult chatty = x::app::run_command("sh", {"-c", "printf 0123456789"}, {.limit = 4});

    EXPECT_TRUE(slow.timedOut);
    EXPECT_EQ(slow.code, -1);
    EXPECT_EQ(chatty.output, "0123");
    EXPECT_TRUE(chatty.truncated);
}

TEST_F(CommandTest, Missing)
{
    EXPECT_EQ(x::app::run_command("xtest-no-such-program", {}).code, -1);
    try {
        const x::app::Command command("xtest-no-such-program", {});
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::Process);
    }
}

// A file in memory holds it on Linux, a pipe elsewhere
TEST_F(CommandTest, LargeInput)
{
    const std::string input(100000, 'x');
    #ifdef __linux__
        EXPECT_EQ(x::app::run_command("cat", {}, {.input = input}).output, input);
    #else
        try {
            const x::app::Command command("cat", {}, {.input = input});
            FAIL() << "Expected an exception";
        } catch (const utils::exception::IException& e) {
            EXPECT_EQ(e.getCode(), utils::exception::InternalCode::InvalidArgument);
        }
    #endif
}

// The end is waited for, also when the output was closed before it
TEST_F(CommandTest, ClosedOutputAndNoCapture)
{
    const x::app::CommandResult closed = x::app::run_command("sh", {"-c", "exec 1>&- 2>&-; sleep 5"}, {.timeout = 200ms});
    const x::app::CommandResult dropped = x::app::run_command("sh", {"-c", "echo out; exit 2"}, {.capture = false});

    EXPECT_TRUE(closed.timedOut);
    EXPECT_EQ(dropped.code, 2);
    EXPECT_EQ(dropped.output, "");
}

// The program reads on its descriptor 3 and answers on its 4
TEST_F(CommandTest, GrandchildKeepsThePipe)
{
    const x::app::CommandResult result = x::app::run_command("sh", {"-c", "sleep 5 & echo out"}, {.timeout = 4s});

    EXPECT_FALSE(result.timedOut);
    EXPECT_EQ(result.code, 0);
    EXPECT_EQ(result.output, "out\n");
}

TEST_F(CommandTest, Channel)
{
    x::app::Command command("sh", {"-c", "cat <&3 >&4"}, {.channel = true});
    x::app::Command plain("sh", {"-c", "true"});
    std::string answer;

    ASSERT_TRUE(command.send("hello"));
    for (int i = 0; i < 100 && answer.size() < 5 && command.receive(answer, 100ms); ++i) continue;
    EXPECT_EQ(answer, "hello");
    EXPECT_FALSE(plain.send("hello"));
    EXPECT_FALSE(plain.receive(answer));
}

TEST_F(CommandTest, Killed)
{
    x::app::Command command("sleep", {"5"});

    command.kill();
    EXPECT_EQ(command.wait(), -1);
}

/* ------------------------------- detached and attached ------------------------------- */

TEST_F(CommandTest, Detached)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path result = sandbox.path("result");
    const x::app::DetachedOptions options = {.folder = sandbox.path(), .environment = {{"XTEST_WORD", "a b;$HOME"}}, .console = false};

    const long long pid = x::app::start_detached("sh", {"-c", "printf '%s|%s' \"$XTEST_WORD\" \"$(pwd -P)\" > part && mv part result"}, options);

    EXPECT_GT(pid, 0);
    for (int i = 0; i < 500 && !std::filesystem::exists(result); i++)
        std::this_thread::sleep_for(10ms);
    EXPECT_EQ(x::app::read_file(result), "a b;$HOME|" + std::filesystem::canonical(sandbox.path()).string());
}

TEST_F(CommandTest, DetachedRefused)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path script = sandbox.path("tool.bat");

    x::app::write_file(script, "#!/bin/sh\n");
    std::filesystem::permissions(script, std::filesystem::perms::owner_all);
    EXPECT_THROW((void)x::app::start_detached(script.string(), {"a&calc"}), utils::exception::IException);
    EXPECT_THROW((void)x::app::start_detached("xtest-no-such-program", {}), utils::exception::IException);
}

TEST_F(CommandTest, Attached)
{
    EXPECT_EQ(x::app::run_attached("sh", {"-c", "exit 3"}), 3);
    EXPECT_EQ(x::app::run_attached("sh", {"-c", "kill -9 $$"}), 128 + 9);
    EXPECT_THROW((void)x::app::run_attached("xtest-no-such-program", {}), utils::exception::IException);
}

/* ---------------------- folder, environment, tree ----------------------- */

// All the output of a program, until it closes it
static std::string output_of(x::app::Command& command, const std::string_view until = "")
{
    std::string output;

    for (int i = 0; i < 100 && command.read(output, 100ms); ++i)
        if (!until.empty() && output.find(until) != std::string::npos) break;
    return output;
}

// No longer in the list of the system (an ended one can stay a moment)
static bool wait_gone(const long long pid)
{
    for (int i = 0; i < 500 && !x::app::process_tree(pid).empty(); ++i)
        std::this_thread::sleep_for(10ms);
    return x::app::process_tree(pid).empty();
}

TEST_F(CommandTest, FolderAndEnvironment)
{
    x::testkit::Sandbox sandbox;
    const x::app::CommandOptions options = {.folder = sandbox.path(), .environment = {{"XTEST_WORD", "a b;$HOME"}}};
    const x::app::CommandResult result = x::app::run_command("sh", {"-c", "printf '%s|%s' \"$XTEST_WORD\" \"$(pwd -P)\""}, options);

    EXPECT_EQ(result.code, 0);
    EXPECT_EQ(result.output, "a b;$HOME|" + std::filesystem::canonical(sandbox.path()).string());
    EXPECT_EQ(x::app::run_command("sh", {"-c", "true"}, {.folder = sandbox.path("nothing")}).code, -1);
}

TEST_F(CommandTest, Pid)
{
    x::app::Command command("sh", {"-c", "echo $$"});

    EXPECT_EQ(output_of(command), std::to_string(command.pid()) + "\n");
    EXPECT_EQ(command.wait(), 0);
}

TEST_F(CommandTest, TreeKilled)
{
    x::app::Command command("sh", {"-c", "sleep 30 & echo $!; wait"}, {.tree = true});
    const long long child = std::stoll(output_of(command, "\n"));

    command.killTree();
    EXPECT_EQ(command.wait(), -1);
    EXPECT_TRUE(wait_gone(child));
}

TEST_F(CommandTest, TreeKilledAtTheTimeout)
{
    const x::app::CommandResult result = x::app::run_command("sh", {"-c", "sleep 30 & echo $!; wait"}, {.timeout = 500ms, .tree = true});

    EXPECT_TRUE(result.timedOut);
    ASSERT_FALSE(result.output.empty());
    EXPECT_TRUE(wait_gone(std::stoll(result.output)));
}

TEST_F(CommandTest, PausedThenResumed)
{
    x::app::Command command("sh", {"-c", "sleep 0.3; echo done"}, {.tree = true});
    std::string output;

    ASSERT_TRUE(command.pause());
    (void)command.read(output, 700ms);
    EXPECT_EQ(output, "");
    ASSERT_TRUE(command.resume());
    EXPECT_EQ(output_of(command), "done\n");
    EXPECT_EQ(command.wait(), 0);
    EXPECT_FALSE(command.pause()); // ended
}

// A limit the system cannot apply leaves the program run
TEST_F(CommandTest, LimitsAndBackground)
{
    const x::app::CommandResult limited = x::app::run_command("sh", {"-c", "echo ok"}, {.memoryMax = 256 * 1024 * 1024, .cpuShare = 50});
    const x::app::CommandResult background = x::app::run_command("sh", {"-c", "echo ok"}, {.background = true});

    EXPECT_EQ(limited.output, "ok\n");
    EXPECT_EQ(background.output, "ok\n");
}

#ifdef _WIN32

    // The arguments reach the script as words: none is read as a command of cmd.exe
    TEST(CommandScript, ArgumentsNotCommands)
    {
        x::testkit::Sandbox sandbox;
        const std::filesystem::path script = sandbox.path("echo.cmd");

        x::app::write_file(script, "@echo off\r\necho %1\r\n");
        const x::app::CommandResult result = x::app::run_command(script.string(), {"a & echo injected"});
        EXPECT_EQ(result.code, 0);
        EXPECT_EQ(result.output.find("\ninjected"), std::string::npos);
        EXPECT_EQ(x::app::run_command(script.string(), {"line\nbreak"}).code, -1); // cannot be quoted: refused
    }

#endif
