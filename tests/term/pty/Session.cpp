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
##  @file Session.cpp

File Description:
##  Unit tests of Session
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include "../tools/expect_code.hpp"
#include <x/testkit/term/FakePty.hpp>
#include <x/term/pty/Session.hpp>
#include <x/term/pty/Pty.hpp>
#include <gtest/gtest.h>
#include <functional>
#include <thread>
#include <atomic>
#include <memory>

using namespace std::chrono_literals;

static bool wait_for_(const std::function<bool(void)>& done)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + 5s;

    while (!done() && std::chrono::steady_clock::now() < end)
        std::this_thread::sleep_for(1ms);
    return done();
}

class SessionTest: public ::testing::Test {
    protected:
        x::testkit::FakePty* _fake = nullptr; // owned by the session

        std::unique_ptr<x::term::Session> make(const std::size_t keep = x::term::Session::KEEP)
        {
            std::unique_ptr<x::testkit::FakePty> pty = std::make_unique<x::testkit::FakePty>();

            this->_fake = pty.get();
            return std::make_unique<x::term::Session>(std::move(pty), keep);
        }
};

/* ------------------------------- Session ------------------------------- */

TEST_F(SessionTest, ReadFromAnOffset)
{
    const std::unique_ptr<x::term::Session> session = this->make();

    session->start({});
    this->_fake->produce("hello");
    const x::term::SessionOutput first = session->read(0, 5s);
    EXPECT_EQ(first.data, "hello");
    EXPECT_EQ(first.from, 0u);
    EXPECT_EQ(first.next, 5u);
    EXPECT_FALSE(first.closed);
    EXPECT_EQ(session->read(3).data, "lo");
    EXPECT_EQ(session->read(99).from, 5u);
    EXPECT_EQ(session->read(5, 1ms).data, "");
}

TEST_F(SessionTest, OldestBytesDropped)
{
    const std::unique_ptr<x::term::Session> session = this->make(8);

    session->start({});
    this->_fake->produce("0123456789abcdef");
    const x::term::SessionOutput output = session->read(0, 5s);
    EXPECT_EQ(output.from, 8u);
    EXPECT_EQ(output.data, "89abcdef");
}

TEST_F(SessionTest, AttachRedrawsTheScreen)
{
    const std::unique_ptr<x::term::Session> session = this->make();
    x::term::Vt viewer(x::term::Size{});

    session->start({});
    this->_fake->produce("x\x1b[31");
    (void)session->read(0, 5s);
    const x::term::SessionOutput attached = session->attach();
    viewer.feed(attached.data);
    viewer.feed("mY");
    EXPECT_EQ(attached.next, 5u);
    EXPECT_EQ(viewer.screen().line(0), "xY");
    EXPECT_EQ(viewer.screen().at(1, 0).style.fg, x::term::Color::indexed(1));
}

TEST_F(SessionTest, ReportsAnswered)
{
    const std::unique_ptr<x::term::Session> session = this->make();

    session->start({});
    this->_fake->produce("\x1b[6n");
    EXPECT_TRUE(wait_for_([this] {return this->_fake->written() == "\x1b[1;1R";}));
}

TEST_F(SessionTest, WriteResizeAndScreen)
{
    const std::unique_ptr<x::term::Session> session = this->make();
    x::term::Size size;

    session->start({});
    session->write("ls\r");
    session->resize({40, 10});
    session->inspect([&size](const x::term::Vt& screen) {size = screen.size();});
    EXPECT_EQ(this->_fake->written(), "ls\r");
    EXPECT_EQ(size, (x::term::Size{40, 10}));
    ASSERT_EQ(this->_fake->sizes().size(), 1u);
}

TEST_F(SessionTest, EndAndListener)
{
    const std::unique_ptr<x::term::Session> session = this->make();
    std::atomic<int> told = 0;

    session->listen([&told] {++told;});
    session->start({});
    EXPECT_FALSE(session->exitCode().has_value());
    this->_fake->finish(2);
    EXPECT_TRUE(session->read(0, 5s).closed);
    EXPECT_TRUE(wait_for_([&told] {return told > 0;}));
    EXPECT_EQ(session->exitCode(), 2);
}

TEST_F(SessionTest, Terminate)
{
    const std::unique_ptr<x::term::Session> session = this->make();

    session->start({});
    session->terminate();
    EXPECT_TRUE(this->_fake->terminated());
    EXPECT_TRUE(session->read(0, 5s).closed);
}

TEST_F(SessionTest, Errors)
{
    const std::unique_ptr<x::term::Session> session = this->make();

    session->start({});
    EXPECT_CODE(session->start({}), InvalidAction);
    EXPECT_CODE(x::term::Session(nullptr), InvalidArgument);
}

TEST_F(SessionTest, ATerminalWhichStaysIsStillRead)
{
    const std::unique_ptr<x::term::Session> session = this->make();

    EXPECT_FALSE(session->release().has_value()); // not started
    session->start({});
    EXPECT_FALSE(session->release().has_value()); // this terminal can not be handed over
    this->terminal->produce("after");
    EXPECT_TRUE(wait_for_([&session] {return session->read(0).data == "after";}));
    EXPECT_FALSE(session->read(0).closed);
}

#ifndef _WIN32

    TEST(Session, HandedOverToAnotherOne)
    {
        std::unique_ptr<x::term::Session> before = std::make_unique<x::term::Session>(std::make_unique<x::term::Pty>());
        x::term::Session after(std::make_unique<x::term::Pty>());
        x::term::PtyOptions options;
        std::string shown;

        options.program = "/bin/sh";
        options.arguments = {"-c", "printf 'first\\n'; read a; printf 'got %s\\n' \"$a\""};
        before->start(options);
        ASSERT_TRUE(wait_for_([&before] {return before->read(0).data.find("first") != std::string::npos;}));
        const std::optional<x::term::SessionHandover> handover = before->release();

        ASSERT_TRUE(handover.has_value());
        before.reset(); // the program goes on
        ASSERT_TRUE(after.adopt(*handover));
        EXPECT_NE(after.read(0).data.find("first"), std::string::npos);
        after.write("two\n");
        ASSERT_TRUE(wait_for_([&after] {return after.read(0).data.find("got two") != std::string::npos;}));
        after.inspect([&shown](const x::term::Vt& screen) {shown = screen.text();});
        EXPECT_NE(shown.find("first"), std::string::npos);
        EXPECT_NE(shown.find("got two"), std::string::npos);
    }

#endif
