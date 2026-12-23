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
##  @file Loop.cpp

File Description:
##  Unit tests of Loop
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "../tools/expect_code.hpp"
#include <x/testkit/term/FakeTerminal.hpp>
#include <x/term/tui/Loop.hpp>
#include <gtest/gtest.h>
#include <csignal>
#include <string>
#include <thread>
#include <vector>

using namespace std::chrono_literals;

static const x::term::Loop::Draw NOTHING = [](x::term::Grid&) -> std::optional<x::term::Point> {return std::nullopt;};

/* ------------------------------- Loop ------------------------------- */

TEST(Loop, EventsAndFrames)
{
    x::testkit::FakeTerminal terminal({20, 2});
    x::term::Loop loop(terminal, {});
    std::string typed;

    terminal.type("ab");
    loop.run([&typed](const x::term::Event& event) {typed += x::term::key_name(std::get<x::term::Key>(event));},
        [&typed](x::term::Grid& frame) -> std::optional<x::term::Point> {
            frame.text(0, 0, "typed " + typed, {});
            return std::nullopt;
        });
    EXPECT_EQ(typed, "ab");
    EXPECT_EQ(terminal.entered(), 1);
    EXPECT_EQ(terminal.left(), 1);
    EXPECT_EQ(terminal.screen().screen().line(0), "typed ab");
}

TEST(Loop, Quit)
{
    x::testkit::FakeTerminal terminal;
    x::term::Loop loop(terminal, {});
    int events = 0;

    terminal.type("q");
    terminal.type("x");
    loop.run([&](const x::term::Event&) {++events; loop.quit();}, NOTHING);
    EXPECT_EQ(events, 1);
    EXPECT_EQ(terminal.left(), 1);
}

TEST(Loop, ResizeIsAnEvent)
{
    x::testkit::FakeTerminal terminal({10, 2});
    x::term::Loop loop(terminal, {});
    std::vector<x::term::Size> sizes;

    terminal.type("a");
    terminal.idle();
    loop.run([&](const x::term::Event& event) {
        if (const x::term::Resize* resize = std::get_if<x::term::Resize>(&event)) sizes.push_back(resize->size);
        else terminal.resize({20, 5});
    }, NOTHING);
    EXPECT_EQ(sizes, (std::vector<x::term::Size>{{20, 5}}));
}

TEST(Loop, LoneEscapeAfterSilenceAndTicks)
{
    x::testkit::FakeTerminal terminal;
    x::term::Loop loop(terminal, {});
    int escapes = 0;
    int ticks = 0;

    terminal.type("\x1b");
    terminal.idle();
    terminal.idle();
    loop.every(1ms, [&ticks] {++ticks; std::this_thread::sleep_for(60ms);});
    loop.run([&escapes](const x::term::Event& event) {escapes += x::term::is_key(event, "escape") ? 1 : 0;},
        [](x::term::Grid&) -> std::optional<x::term::Point> {
            std::this_thread::sleep_for(5ms); // the first tick is due at the first turn
            return std::nullopt;
        });
    EXPECT_EQ(escapes, 1);
    EXPECT_GT(ticks, 0);
}

TEST(Loop, TerminalLeftOnError)
{
    x::testkit::FakeTerminal terminal;
    x::term::Loop loop(terminal, {});
    const x::term::Loop::Handle fail = [](const x::term::Event&) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "handler");
    };

    terminal.type("a");
    EXPECT_CODE(loop.run(fail, NOTHING), Read);
    EXPECT_EQ(terminal.left(), 1);
    loop.run(fail, NOTHING); // may run again, no input left
    EXPECT_EQ(terminal.entered(), 2);
}

TEST(Loop, NotTwice)
{
    x::testkit::FakeTerminal terminal;
    x::term::Loop loop(terminal, {});

    terminal.type("a");
    loop.run([&](const x::term::Event&) {EXPECT_CODE(loop.run([](const x::term::Event&) {}, NOTHING), InvalidAction);}, NOTHING);
}

static volatile std::sig_atomic_t received = 0;

static void receive(const int number)
{
    received = number;
    (void)std::signal(number, receive); // one shot on Windows
}

TEST(Loop, SignalGivesTheTerminalBackThenReachesTheProgram)
{
    x::testkit::FakeTerminal terminal;
    x::term::Loop loop(terminal, {});
    void (*former)(int) = std::signal(SIGTERM, receive);
    int events = 0;

    received = 0;
    terminal.type("a");
    terminal.type("b");
    loop.run([&events](const x::term::Event&) {
        ++events;
        (void)std::raise(SIGTERM);
    }, NOTHING);
    EXPECT_EQ(events, 1);
    EXPECT_EQ(terminal.left(), 1);
    EXPECT_EQ(received, SIGTERM);
    (void)std::signal(SIGTERM, former);
}

TEST(Loop, KeptSignalsStayTheOnesOfTheProgram)
{
    x::testkit::FakeTerminal terminal;
    x::term::Loop loop(terminal, {});
    void (*former)(int) = std::signal(SIGTERM, receive);
    int events = 0;

    received = 0;
    loop.keepSignals();
    terminal.type("a");
    terminal.type("b");
    loop.run([&events](const x::term::Event&) {
        ++events;
        (void)std::raise(SIGTERM);
    }, NOTHING);
    EXPECT_EQ(events, 2);
    EXPECT_EQ(received, SIGTERM);
    (void)std::signal(SIGTERM, former);
}
