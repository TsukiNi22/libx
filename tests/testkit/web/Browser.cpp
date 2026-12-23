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
##  @file Browser.cpp

File Description:
##  Unit tests of the commands of the Browser & of the key names
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/web/FakeChannel.hpp"
#include "x/testkit/web/Browser.hpp"
#include "x/testkit/web/keys.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <fstream>

using namespace std::chrono_literals;

// A page with one element "#there" that says "Hello"
class BrowserTest: public ::testing::Test {
    protected:
        std::vector<std::string> _names; // of the commands, kept after the browser
        std::string _screenshot = "UE5H"; // base64 of "PNG"
        x::testkit::FakeChannel* _channel = nullptr;

        std::unique_ptr<x::testkit::Browser> make(void)
        {
            std::unique_ptr<x::testkit::FakeChannel> fake = std::make_unique<x::testkit::FakeChannel>(
                [this](const x::testkit::MarionetteCommand& command) {return this->answer(command);});

            this->_channel = fake.get();
            return std::make_unique<x::testkit::Browser>(std::move(fake));
        };

        std::optional<x::app::Value> answer(const x::testkit::MarionetteCommand& command)
        {
            this->_names.push_back(command.name);
            if (command.name == "WebDriver:FindElement") {
                if (command.params.at("value") != "#there") return std::nullopt;
                return x::app::Value{{"value", {{"element-6066-11e4-a52e-4f735466cecf", "e1"}}}};
            }
            if (command.name == "WebDriver:GetElementText") return x::app::Value{{"value", "Hello"}};
            if (command.name == "WebDriver:TakeScreenshot") return x::app::Value{{"value", this->_screenshot}};
            if (command.name == "WebDriver:ExecuteScript") return x::app::Value{{"value", false}};
            return x::app::Value::object();
        };
};

static void expect_code(const std::function<void(void)>& run, const utils::exception::InternalCode code)
{
    try {
        run();
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), code);
    }
}

/* ------------------------------- Browser ------------------------------- */

TEST_F(BrowserTest, SessionOpenedAndClosed)
{
    (void)this->make();
    EXPECT_EQ(this->_names, (std::vector<std::string>{"WebDriver:NewSession", "WebDriver:DeleteSession"}));
}

TEST_F(BrowserTest, ElementActions)
{
    const std::unique_ptr<x::testkit::Browser> browser = this->make();

    browser->click("#there");
    EXPECT_EQ(this->_channel->commands().back().name, "WebDriver:ElementClick");
    EXPECT_EQ(this->_channel->commands().back().params.at("id"), "e1");
    browser->type("#there", "é ☂");
    EXPECT_EQ(this->_channel->commands().back().params.at("text"), "é ☂");
    EXPECT_EQ(browser->text("#there"), "Hello");
    browser->press("Escape");
    EXPECT_EQ(this->_names.at(this->_names.size() - 2), "WebDriver:PerformActions");
    EXPECT_EQ(this->_names.back(), "WebDriver:ReleaseActions");
}

TEST_F(BrowserTest, Errors)
{
    const std::unique_ptr<x::testkit::Browser> browser = this->make();

    expect_code([&browser](void) {browser->click("#nothing");}, utils::exception::InternalCode::UnknownKey);
    expect_code([&browser](void) {(void)browser->execute("return 1;", "not a list");}, utils::exception::InternalCode::InvalidArgument);
    expect_code([&browser](void) {browser->press("NoSuchKey");}, utils::exception::InternalCode::InvalidArgument);
}

TEST_F(BrowserTest, PageAndWait)
{
    const std::unique_ptr<x::testkit::Browser> browser = this->make();

    browser->open("about:blank");
    EXPECT_EQ(this->_names.at(1), "WebDriver:Navigate");
    EXPECT_EQ(this->_names.at(2), "WebDriver:ExecuteScript"); // the errors are collected
    EXPECT_FALSE(browser->exists("#there"));
    EXPECT_FALSE(browser->waitFor("#there", 30ms));
    EXPECT_FALSE(browser->waitText("never", 0ms));
}

TEST_F(BrowserTest, Screenshot)
{
    x::testkit::Sandbox sandbox;
    const std::unique_ptr<x::testkit::Browser> browser = this->make();

    browser->screenshot(sandbox.path("shot.png"));
    std::ifstream file(sandbox.path("shot.png"), std::ios::binary);
    EXPECT_EQ(std::string(std::istreambuf_iterator<char>(file), {}), "PNG");

    this->_screenshot.clear();
    expect_code([&browser, &sandbox](void) {browser->screenshot(sandbox.path("empty.png"));}, utils::exception::InternalCode::Write);
}

/* ------------------------------- keys ------------------------------- */

// <type, value> of each action
static std::vector<std::pair<std::string, std::string>> actions_of(const std::string_view keys)
{
    std::vector<std::pair<std::string, std::string>> list;
    const x::app::Value params = x::testkit::keys::actions(keys);

    for (const x::app::Value& action: params.at("actions").at(0).at("actions"))
        list.emplace_back(action.at("type").get<std::string>(), action.at("value").get<std::string>());
    return list;
}

TEST(BrowserKeys, Combination)
{
    EXPECT_EQ(actions_of("Ctrl+K"), (std::vector<std::pair<std::string, std::string>>{
        {"keyDown", "\uE009"}, {"keyDown", "k"}, {"keyUp", "k"}, {"keyUp", "\uE009"}}));
}

TEST(BrowserKeys, OneKey)
{
    EXPECT_EQ(actions_of("Tab").at(0).second, "\uE004");
    EXPECT_EQ(actions_of("+").at(0).second, "+");
    EXPECT_EQ(actions_of("é").at(0).second, "é");
    EXPECT_EQ(actions_of("Ctrl++").at(1).second, "+");
    EXPECT_EQ(actions_of("Shift+A").at(1).second, "A");
}

TEST(BrowserKeys, Unknown)
{
    for (const std::string_view keys: {"", "Ctrl+Foo", "ab"})
        expect_code([keys](void) {(void)x::testkit::keys::actions(keys);}, utils::exception::InternalCode::InvalidArgument);
}
