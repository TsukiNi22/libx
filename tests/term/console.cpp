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
##  @file console.cpp

File Description:
##  Unit tests of RawConsole, read_secret and ask_yes
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
// xstyle: ignore-file LU-SYSCALL (the standard streams of the test are replaced)

#include "x/term/console.hpp"
#include <gtest/gtest.h>
#include <chrono>
#include <string>
#include <array>

#ifndef _WIN32 // the standard input is replaced by a pipe or a pseudo terminal
    #include <termios.h>
    #include <unistd.h>
    #include <fcntl.h>
    #include <cstdlib>
    #include <thread>

    using namespace std::chrono_literals;

    // Standard input of the test binary replaced while it lives
    class Input {
        private:
            int _former = -1;

        public:
            explicit Input(const int file): _former{::dup(STDIN_FILENO)} {(void)::dup2(file, STDIN_FILENO);};
            ~Input() {(void)::dup2(this->_former, STDIN_FILENO); (void)::close(this->_former);};
    };

    static std::string rest_of(const int file)
    {
        std::array<char, 256> buffer;
        const ssize_t count = ::read(file, buffer.data(), buffer.size());

        return count > 0 ? std::string(buffer.data(), static_cast<std::size_t>(count)) : "";
    }

    /* ------------------------------- read_secret ------------------------------- */

    TEST(ReadSecret, LinesOfAPipe)
    {
        std::array<int, 2> ends = {-1, -1};

        ASSERT_EQ(::pipe(ends.data()), 0);
        ASSERT_EQ(::write(ends[1], "first pass\r\n\nlast", 17), 17);
        (void)::close(ends[1]);
        {
            const Input input(ends[0]);
            EXPECT_EQ(x::term::read_secret("prompt: "), "first pass");
            EXPECT_EQ(x::term::read_secret("prompt: "), ""); // an empty line is an answer
            EXPECT_EQ(x::term::read_secret("prompt: "), "last"); // no line break at the end
            EXPECT_EQ(x::term::read_secret("prompt: "), std::nullopt);
        }
        (void)::close(ends[0]);
    }

    TEST(ReadSecret, NothingAfterTheLineIsConsumed)
    {
        std::array<int, 2> ends = {-1, -1};

        ASSERT_EQ(::pipe(ends.data()), 0);
        ASSERT_EQ(::write(ends[1], "secret\nnext command\n", 20), 20);
        {
            const Input input(ends[0]);
            EXPECT_EQ(x::term::read_secret(""), "secret");
        }
        EXPECT_EQ(rest_of(ends[0]), "next command\n");
        (void)::close(ends[0]);
        (void)::close(ends[1]);
    }

    /* ------------------------------- ask_yes ------------------------------- */

    // What ask_yes says on a pseudo terminal where `before` waits and `typed` comes after the question
    static std::optional<bool> answered(const std::string& before, const std::string& typed, const std::chrono::milliseconds limit)
    {
        const int master = ::posix_openpt(O_RDWR | O_NOCTTY);

        if (master < 0 || ::grantpt(master) != 0 || ::unlockpt(master) != 0) return std::nullopt;

        const int slave = ::open(::ptsname(master), O_RDWR | O_NOCTTY);
        std::optional<bool> answer;
        {
            const Input input(slave);
            EXPECT_EQ(::write(master, before.data(), before.size()), static_cast<ssize_t>(before.size()));
            std::thread user([master, &typed]() {
                std::this_thread::sleep_for(200ms);
                EXPECT_EQ(::write(master, typed.data(), typed.size()), static_cast<ssize_t>(typed.size()));
            });
            answer = x::term::ask_yes("Run it?", limit);
            user.join();
        }
        (void)::close(slave);
        (void)::close(master);
        return answer;
    }

    TEST(AskYes, YesOnlyWhenTyped)
    {
        EXPECT_EQ(answered("", "y\r", 5s), true);
        EXPECT_EQ(answered("", "YeS\r", 5s), true);
        EXPECT_EQ(answered("", "\r", 5s), false);
        EXPECT_EQ(answered("", "yo\r", 5s), false);
        EXPECT_EQ(answered("", "n\x7fy\r", 5s), true); // erased then typed again
        EXPECT_EQ(answered("y\r", "n\r", 5s), false); // typed before the question
    }

    TEST(AskYes, NoAnswer)
    {
        EXPECT_EQ(answered("", "", 300ms), std::nullopt);
        EXPECT_EQ(answered("", "y", 500ms), std::nullopt); // not ended
        EXPECT_EQ(answered("", "\x04", 5s), std::nullopt);
    }

    TEST(AskYes, NeedsATerminal)
    {
        std::array<int, 2> ends = {-1, -1};

        ASSERT_EQ(::pipe(ends.data()), 0);
        ASSERT_EQ(::write(ends[1], "y\n", 2), 2);
        {
            const Input input(ends[0]);
            EXPECT_EQ(x::term::ask_yes("Run it?", 1s), std::nullopt);
        }
        (void)::close(ends[0]);
        (void)::close(ends[1]);
    }

    /* ------------------------------- RawConsole ------------------------------- */

    TEST(RawConsole, NeedsATerminal)
    {
        std::array<int, 2> ends = {-1, -1};

        ASSERT_EQ(::pipe(ends.data()), 0);
        {
            const Input input(ends[0]);
            EXPECT_THROW(x::term::RawConsole console, utils::exception::IException);
        }
        (void)::close(ends[0]);
        (void)::close(ends[1]);
    }

    TEST(RawConsole, RawThenAsBefore)
    {
        const int master = ::posix_openpt(O_RDWR | O_NOCTTY);

        ASSERT_GE(master, 0);
        ASSERT_EQ(::grantpt(master), 0);
        ASSERT_EQ(::unlockpt(master), 0);
        const int slave = ::open(::ptsname(master), O_RDWR | O_NOCTTY);
        ASSERT_GE(slave, 0);
        struct termios before = {};
        struct termios during = {};
        struct termios after = {};
        ASSERT_EQ(::tcgetattr(slave, &before), 0);
        {
            const Input input(slave);
            x::term::RawConsole console;
            std::string typed;

            ASSERT_EQ(::tcgetattr(slave, &during), 0);
            ASSERT_EQ(::write(master, "a\x03", 2), 2); // Ctrl+C is a byte like the others
            for (int i = 0; i < 100 && typed.size() < 2; i++)
                EXPECT_TRUE(console.read(typed, 10ms));
            EXPECT_EQ(typed, "a\x03");
        }
        ASSERT_EQ(::tcgetattr(slave, &after), 0);
        EXPECT_EQ(during.c_lflag & (ECHO | ICANON | ISIG), 0U);
        EXPECT_EQ(after.c_lflag, before.c_lflag);
        (void)::close(slave);
        (void)::close(master);
    }

#endif
