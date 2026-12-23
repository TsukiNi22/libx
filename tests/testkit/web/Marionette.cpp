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
##  @file Marionette.cpp

File Description:
##  Unit tests of the framing & of the Marionette client
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/web/FakeChannel.hpp"
#include "x/testkit/web/Marionette.hpp"
#include "x/testkit/web/frames.hpp"
#include <gtest/gtest.h>
#include <algorithm>

using namespace std::chrono_literals;

// Gives the bytes it was built with, a few at a time, then nothing
class ScriptedChannel: public x::testkit::IChannel {
    private:
        std::string _out;

    public:
        explicit ScriptedChannel(std::string bytes)
        : _out{std::move(bytes)}
        { /* Nothing */ };

        void send(_unused std::string_view bytes) override { /* Nothing */ };

        std::size_t receive(std::span<char> out, _unused const std::chrono::milliseconds timeout) override
        {
            const std::size_t size = std::min({out.size(), this->_out.size(), std::size_t{7}});
            (void)this->_out.copy(out.data(), size);
            this->_out.erase(0, size);
            return size;
        };
};

static std::string greeting(void)
{
    return x::testkit::frames::frame({{"applicationType", "gecko"}, {"marionetteProtocol", 3}});
}

static void expect_code(const std::function<void(void)>& run, const utils::exception::InternalCode code)
{
    try {
        run();
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), code);
    }
}

/* ------------------------------- frames ------------------------------- */

TEST(Frames, WholeAndPartialMessages)
{
    const std::string two = x::testkit::frames::frame({1, 2}) + x::testkit::frames::frame("é");
    std::string buffer;

    EXPECT_EQ(x::testkit::frames::frame({1, 2}), "5:[1,2]");
    for (const char c: two.substr(0, 6)) {
        buffer += c;
        EXPECT_FALSE(x::testkit::frames::take(buffer, 100).has_value());
    }
    buffer += two.substr(6);
    EXPECT_EQ(x::testkit::frames::take(buffer, 100), (x::app::Value{1, 2}));
    EXPECT_EQ(x::testkit::frames::take(buffer, 100), x::app::Value("é"));
    EXPECT_TRUE(buffer.empty());
}

TEST(Frames, Refused)
{
    for (const std::string& wrong: {std::string("101:[]"), std::string("x:[]"), std::string("2x:[]"), std::string("2:{x"), std::string(24, '1')})
        expect_code([&wrong](void) {
            std::string buffer = wrong;
            (void)x::testkit::frames::take(buffer, 100);
        }, utils::exception::InternalCode::Parser);
}

/* ------------------------------- Marionette ------------------------------- */

TEST(Marionette, CallsAndAnswers)
{
    std::unique_ptr<x::testkit::FakeChannel> channel = std::make_unique<x::testkit::FakeChannel>(
        [](const x::testkit::MarionetteCommand& command) {return std::optional<x::app::Value>{{{"value", command.name}}};});
    const x::testkit::FakeChannel* seen = channel.get();
    x::testkit::Marionette marionette(std::move(channel));

    EXPECT_EQ(marionette.call("WebDriver:NewSession").at("value"), "WebDriver:NewSession");
    EXPECT_EQ(marionette.call("WebDriver:Navigate", {{"url", "about:blank"}}).at("value"), "WebDriver:Navigate");
    ASSERT_EQ(seen->commands().size(), 2u);
    EXPECT_EQ(seen->commands()[0].params, x::app::Value::object());
    EXPECT_EQ(seen->commands()[1].params.at("url"), "about:blank");
}

TEST(Marionette, RefusedCommand)
{
    x::testkit::Marionette marionette(std::make_unique<x::testkit::FakeChannel>(
        [](const x::testkit::MarionetteCommand&) {return std::optional<x::app::Value>{};}));

    expect_code([&marionette](void) {(void)marionette.call("WebDriver:Back");}, utils::exception::InternalCode::InvalidAction);
}

TEST(Marionette, LateAnswerIgnored)
{
    x::testkit::Marionette marionette(std::make_unique<ScriptedChannel>(greeting()
        + x::testkit::frames::frame({1, 99, nullptr, {{"value", "late"}}})
        + x::testkit::frames::frame({1, 0, nullptr, {{"value", "mine"}}})));

    EXPECT_EQ(marionette.call("WebDriver:GetTitle").at("value"), "mine");
}

TEST(Marionette, WrongGreeting)
{
    expect_code([](void) {
        const x::testkit::Marionette marionette(std::make_unique<ScriptedChannel>(x::testkit::frames::frame({{"applicationType", "other"}})));
    }, utils::exception::InternalCode::Parser);
}

TEST(Marionette, Silence)
{
    expect_code([](void) {
        const x::testkit::Marionette marionette(std::make_unique<ScriptedChannel>(""), 20ms);
    }, utils::exception::InternalCode::Read);

    x::testkit::Marionette marionette(std::make_unique<ScriptedChannel>(greeting()), 20ms);
    expect_code([&marionette](void) {(void)marionette.call("WebDriver:GetTitle");}, utils::exception::InternalCode::Read);
}
