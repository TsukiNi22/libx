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
##  @file TerminalDriver.cpp

File Description:
##  Unit tests of TerminalDriver
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/term/TerminalDriver.hpp"
#include "../../term/tools/expect_code.hpp"
#include "x/testkit/term/FakePty.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <memory>

using namespace std::chrono_literals;

class TerminalDriverTest: public ::testing::Test {
    protected:
        x::testkit::FakePty* _fake = nullptr; // owned by the driver

        std::unique_ptr<x::testkit::TerminalDriver> make(void)
        {
            std::unique_ptr<x::testkit::FakePty> pty = std::make_unique<x::testkit::FakePty>();

            this->_fake = pty.get();
            return std::make_unique<x::testkit::TerminalDriver>(std::move(pty));
        }
};

/* ------------------------------- TerminalDriver ------------------------------- */

TEST_F(TerminalDriverTest, KeysInScreenOut)
{
    const std::unique_ptr<x::testkit::TerminalDriver> driver = this->make();

    driver->start({});
    driver->type("ls");
    driver->press("enter");
    EXPECT_EQ(this->_fake->written(), "ls\r");
    this->_fake->produce("ready\x1b[6n");
    EXPECT_TRUE(driver->waitText("ready"));
    EXPECT_EQ(driver->output(), "ready\x1b[6n");
    EXPECT_EQ(this->_fake->written(), "ls\r\x1b[1;6R");
    EXPECT_FALSE(driver->waitText("absent", 20ms));
}

TEST_F(TerminalDriverTest, ClickAndResize)
{
    const std::unique_ptr<x::testkit::TerminalDriver> driver = this->make();

    driver->start({});
    driver->click(1, 2); // no mouse asked
    EXPECT_EQ(this->_fake->written(), "");
    this->_fake->produce("\x1b[?1000h\x1b[?1006h");
    driver->pump(50ms);
    driver->click(1, 2);
    EXPECT_EQ(this->_fake->written(), "\x1b[<0;2;3M\x1b[<0;2;3m");
    driver->resize({40, 10});
    EXPECT_EQ(driver->screen().size(), (x::term::Size{40, 10}));
    EXPECT_EQ(this->_fake->sizes().size(), 1u);
}

TEST_F(TerminalDriverTest, Exit)
{
    const std::unique_ptr<x::testkit::TerminalDriver> driver = this->make();

    driver->start({});
    EXPECT_FALSE(driver->waitExit(20ms).has_value());
    this->_fake->produce("bye");
    this->_fake->finish(7);
    EXPECT_EQ(driver->waitExit(), 7);
    EXPECT_NE(driver->text().find("bye"), std::string::npos);
    EXPECT_FALSE(driver->waitText("absent", 20ms));
}

TEST_F(TerminalDriverTest, Errors)
{
    const std::unique_ptr<x::testkit::TerminalDriver> driver = this->make();

    driver->start({});
    EXPECT_CODE(driver->press("nothing"), InvalidArgument);
    EXPECT_CODE(x::testkit::TerminalDriver(nullptr), InvalidArgument);
}

// A real process behind a real pseudo terminal
#ifndef _WIN32

    TEST(TerminalDriver, ShellScript)
    {
        x::testkit::Sandbox sandbox;
        x::testkit::TerminalDriver driver;
        x::term::PtyOptions options;

        options.program = "/bin/sh";
        options.arguments = {"-c", "echo name?; read name; echo hello $name; exit 5"};
        driver.start(options);
        ASSERT_TRUE(driver.waitText("name?"));
        driver.type("libx");
        driver.press("enter");
        EXPECT_TRUE(driver.waitText("hello libx"));
        EXPECT_EQ(driver.waitExit(), 5);
    }

#endif
