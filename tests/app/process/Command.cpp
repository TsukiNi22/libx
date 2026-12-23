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
#include <gtest/gtest.h>
#include <chrono>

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

TEST_F(CommandTest, Killed)
{
    x::app::Command command("sleep", {"5"});

    command.kill();
    EXPECT_EQ(command.wait(), -1);
}
