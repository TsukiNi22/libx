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
##  @file Pty.cpp

File Description:
##  Unit tests of Pty
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "../tools/expect_code.hpp"
#include <x/testkit/Sandbox.hpp>
#include <x/term/pty/Pty.hpp>
#include <gtest/gtest.h>
#include <optional>
#include <thread>
#include <array>
#ifndef _WIN32
    #include <unistd.h>
    #include <fcntl.h>
#endif

/* ------------------------------- Pty ------------------------------- */

TEST(Pty, BeforeStart)
{
    x::term::Pty pty;
    std::array<char, 16> buffer = {};

    EXPECT_TRUE(x::term::Pty::available());
    EXPECT_EQ(pty.pid(), -1);
    EXPECT_EQ(pty.handle(), -1);
    EXPECT_EQ(pty.read(buffer, std::chrono::milliseconds{0}), x::term::IPty::CLOSED);
    EXPECT_FALSE(pty.exitCode().has_value());
    EXPECT_FALSE(x::term::default_shell().empty());
}

// The processes of these tests are those of a Unix shell
#ifndef _WIN32

    using namespace std::chrono_literals;

    static x::term::PtyOptions shell_(const std::string& script)
    {
        x::term::PtyOptions options;

        options.program = "/bin/sh";
        options.arguments = {"-c", script};
        return options;
    }

    // Output until the text shows, or until the terminal closes
    static std::string read_(x::term::Pty& pty, const std::string& text = {})
    {
        const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + 10s;
        std::array<char, 4096> buffer = {};
        std::string out;

        while (std::chrono::steady_clock::now() < end) {
            const std::size_t size = pty.read(buffer, 50ms);

            if (size == x::term::IPty::CLOSED) break;
            out.append(buffer.data(), size);
            if (!text.empty() && out.find(text) != std::string::npos) break;
        }
        return out;
    }

    static std::optional<int> wait_(x::term::Pty& pty)
    {
        const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + 10s;

        while (!pty.exitCode() && std::chrono::steady_clock::now() < end)
            std::this_thread::sleep_for(10ms);
        return pty.exitCode();
    }

    TEST(Pty, OutputAndExitCode)
    {
        x::testkit::Sandbox sandbox;
        x::term::Pty pty;

        pty.start(shell_("printf hello; exit 3"));
        EXPECT_GT(pty.pid(), 0);
        EXPECT_NE(read_(pty).find("hello"), std::string::npos);
        EXPECT_EQ(wait_(pty), 3);
    }

    TEST(Pty, Input)
    {
        x::testkit::Sandbox sandbox;
        x::term::Pty pty;

        pty.start(shell_("read line; echo got:$line"));
        pty.write("abc\n");
        EXPECT_NE(read_(pty).find("got:abc"), std::string::npos);
    }

    // A terminal in canonical mode keeps 4095 bytes of a line: a longer one, and one of accents, arrive whole
    TEST(Pty, LongLinesArriveWhole)
    {
        for (const std::string& unit: {std::string("a"), std::string("\xC3\xA9")}) {
            x::testkit::Sandbox sandbox;
            x::term::Pty pty;
            std::string line;

            while (line.size() < 100000) line += unit;
            pty.start(shell_("stty -echo; echo ready; head -n 1 | wc -c; read short; echo short:${#short}"));
            (void)read_(pty, "ready");
            pty.write(line + "\n");
            EXPECT_NE(read_(pty, "100001").find("100001"), std::string::npos) << unit;
            EXPECT_TRUE(pty.drain(5s));
            pty.write(std::string(4001, 'b') + "\n");
            EXPECT_NE(read_(pty, "short:4001").find("short:4001"), std::string::npos) << unit;
        }
    }

    TEST(Pty, LineModeOfTheProgram)
    {
        x::testkit::Sandbox sandbox;
        x::term::Pty pty;

        EXPECT_FALSE(pty.lineMode().has_value());
        pty.start(shell_("stty -echo; echo ready; read secret"));
        (void)read_(pty, "ready");

        const std::optional<x::term::LineMode> mode = pty.lineMode();

        ASSERT_TRUE(mode.has_value());
        EXPECT_FALSE(mode->echo);
        EXPECT_TRUE(mode->canonical);
        pty.write("x\n");
        EXPECT_EQ(wait_(pty), 0);
    }

    TEST(Pty, LostInputIsTold)
    {
        x::testkit::Sandbox sandbox;
        x::term::Pty pty;

        pty.start(shell_("true"));
        EXPECT_EQ(wait_(pty), 0);
        pty.write("never read");
        EXPECT_FALSE(pty.drain(100ms));
    }

    TEST(Pty, SizeAndResize)
    {
        x::testkit::Sandbox sandbox;
        x::term::Pty pty;
        x::term::PtyOptions options = shell_("stty size; read line; stty size");

        options.size = {100, 30};
        pty.start(options);
        EXPECT_NE(read_(pty, "30 100").find("30 100"), std::string::npos);
        pty.resize({90, 20});
        pty.write("\n");
        EXPECT_NE(read_(pty).find("20 90"), std::string::npos);
    }

    TEST(Pty, EnvironmentAndFolder)
    {
        x::testkit::Sandbox sandbox;
        x::term::Pty pty;
        x::term::PtyOptions options = shell_("echo $TERM $FOO; pwd");

        options.environment = {{"FOO", "bar"}};
        options.folder = sandbox.path();
        pty.start(options);
        const std::string output = read_(pty);
        EXPECT_NE(output.find("xterm-256color bar"), std::string::npos);
        EXPECT_NE(output.find(sandbox.path().filename().string()), std::string::npos);
    }

    TEST(Pty, LoginShellName)
    {
        x::testkit::Sandbox sandbox;
        x::term::Pty pty;
        x::term::PtyOptions options = shell_("echo name:$0");

        options.login = true;
        pty.start(options);
        EXPECT_NE(read_(pty).find("name:-sh"), std::string::npos);
    }

    TEST(Pty, Errors)
    {
        x::testkit::Sandbox sandbox;
        x::term::PtyOptions unknown;
        x::term::PtyOptions nowhere = shell_("true");
        x::term::Pty first;
        x::term::Pty second;
        x::term::Pty third;

        unknown.program = "libx-no-such-program";
        nowhere.folder = sandbox.path("missing");
        EXPECT_CODE(first.start(unknown), Process);
        EXPECT_CODE(second.start(nowhere), Process);
        third.start(shell_("true"));
        EXPECT_CODE(third.start(shell_("true")), InvalidAction);
    }

    TEST(Pty, TerminateHangsUp)
    {
        x::testkit::Sandbox sandbox;
        x::term::Pty pty;

        pty.start(shell_("echo ready; sleep 30"));
        (void)read_(pty, "ready");
        pty.terminate();
        EXPECT_EQ(wait_(pty), 129);
    }

    TEST(Pty, TerminateKillsAfterTheDelay)
    {
        x::testkit::Sandbox sandbox;
        x::term::Pty pty;

        pty.start(shell_("trap '' HUP; echo ready; while true; do sleep 1; done"));
        (void)read_(pty, "ready");
        pty.terminate();
        EXPECT_EQ(wait_(pty), 137);
    }

    TEST(Pty, DestructionKills)
    {
        x::testkit::Sandbox sandbox;
        const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
        {
            x::term::Pty pty;
            pty.start(shell_("trap '' HUP; sleep 30"));
        }
        EXPECT_LT(std::chrono::steady_clock::now() - start, 5s);
    }

    TEST(Pty, HandedOverTheProgramGoesOn)
    {
        x::testkit::Sandbox sandbox;
        x::term::Pty before;
        x::term::Pty after;
        x::term::Pty other;

        before.start(shell_("read a; printf 'got %s' \"$a\"; exit 4"));
        const std::optional<x::term::PtyHandover> handover = before.release();

        ASSERT_TRUE(handover.has_value());
        EXPECT_EQ(::fcntl(handover->master, F_GETFD) & FD_CLOEXEC, 0); // open across an exec
        EXPECT_EQ(before.pid(), -1);
        EXPECT_EQ(before.handle(), -1);
        EXPECT_FALSE(before.release().has_value());
        EXPECT_FALSE(other.adopt({handover->master, ::getppid(), {}, 0})); // not a child
        ASSERT_TRUE(after.adopt(*handover));
        EXPECT_FALSE(after.adopt(*handover));
        EXPECT_EQ(after.pid(), handover->pid);
        after.write("one\n");
        EXPECT_NE(read_(after, "got one").find("got one"), std::string::npos);
        EXPECT_EQ(wait_(after), std::optional<int>(4));
    }

    TEST(Pty, AdoptsNothingButATerminal)
    {
        x::term::Pty pty;
        int ends[2] = {-1, -1};

        ASSERT_EQ(::pipe(ends), 0); // xstyle: ignore LU-SYSCALL - raw descriptors are what is tested
        EXPECT_FALSE(pty.adopt({}));
        EXPECT_FALSE(pty.adopt({ends[0], 1234, {}, 0}));
        EXPECT_EQ(pty.pid(), -1);
        ::close(ends[0]);
        ::close(ends[1]);
    }

#endif
