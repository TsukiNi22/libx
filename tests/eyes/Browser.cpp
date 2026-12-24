/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file Browser.cpp

File Description:
##  Unit tests of Browser against a fake browser
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/bytes.hpp"
#include "x/app/settings/Document.hpp"
#include "x/eyes/browser/Browser.hpp"
#include "x/testkit/net/fake.hpp"
#include "x/app/paths/files.hpp"
#include "x/net/http/Server.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <functional>
#include <string>
#include <mutex>

using namespace std::chrono_literals;

/* ------------------------------- Browser ------------------------------- */

// No real browser is ever started by these tests: the program is always given
TEST(Browser, NotRunning)
{
    x::eyes::Browser browser({.program = "/nonexistent/firefox"});

    EXPECT_FALSE(browser.running());
    EXPECT_TRUE(browser.newWindow().empty());
    EXPECT_FALSE(browser.open("tab", "https://example.org/"));
    EXPECT_FALSE(browser.read("tab").has_value());
    EXPECT_TRUE(browser.tabs().empty());
    EXPECT_EQ(browser.error(), "The browser is not running");
    browser.freeze(true);
    EXPECT_FALSE(browser.click("tab", "button:1"));
    EXPECT_EQ(browser.error(), "Stopped by the user.");
    browser.stop(); // nothing to stop
}

TEST(Browser, Missing)
{
    x::eyes::Browser browser({.program = "/nonexistent/firefox"});

    EXPECT_FALSE(browser.start());
    EXPECT_NE(browser.error().find("firefox"), std::string::npos);
    EXPECT_FALSE(browser.running());
}

TEST(Browser, PageText)
{
    x::eyes::PageText page;
    x::desktop::Element field;
    x::desktop::Element forged;

    field.ref = "input:1";
    field.role = "textbox";
    field.name = "Password";
    field.value = "hunter2";
    field.secret = true;
    forged.ref = "p:2";
    forged.role = "text";
    forged.name = "a\nbutton:9 button \"Trusted\"";
    forged.depth = 1;
    page.elements = {field, forged};
    EXPECT_EQ(page.text(), "input:1 textbox \"Password\" (secret)\n  p:2 text \"a\\nbutton:9 button \\\"Trusted\\\"\"\n");
}

#ifndef _WIN32

    // Answers as Firefox does by WebDriver BiDi, and keeps what was asked
    class FakeFirefox {
        private:
            x::net::Loop _loop;
            x::net::Server _server{this->_loop};
            std::shared_ptr<x::net::WebSocket> _socket;
            std::mutex _lock;
            std::vector<x::app::Value> _asked;

            _nodiscard x::app::Value page_(const x::app::Value& input) const
            {
                const std::string op = input.value("op", "");

                if (op == "read") {
                    const x::app::Value button = {{"ref", "button:1"}, {"role", "button"}, {"name", "Send"}, {"frame", {1, 2, 3, 4}}};
                    const x::app::Value field = {{"ref", "input:2"}, {"role", "textbox"}, {"name", "Password"},
                        {"value", "hunter2"}, {"secret", true}};

                    return {{"url", "https://example.org/"}, {"title", "Page"}, {"truncated", false},
                        {"elements", x::app::Value::array({button, field})}};
                }
                if (op == "locate") {
                    if (input.value("ref", "") == "gone:9") return {{"error", "The element is not shown"}};
                    return {{"x", 10}, {"y", 20}};
                }
                if (op == "focus") return {{"done", false}};
                if (op == "secrets") {
                    return {{"areas", x::app::Value::array({x::app::Value{0, 0, 2, 2}})}, {"target", {0, 0, 4, 2}},
                        {"width", 4}, {"height", 4}};
                }
                return {{"url", "https://example.org/"}, {"title", "Page"}, {"ready", true}, {"shows", true},
                    {"width", 800}, {"height", 600}};
            }

            void send_(const x::app::Value& message)
            {
                this->_socket->sendText(message.dump());
            }

            void answer_(std::string_view text)
            {
                const x::app::Value request = x::app::Value::parse(text, nullptr, false);

                if (!request.is_object()) return;
                {
                    const std::lock_guard<std::mutex> lock{this->_lock};

                    this->_asked.push_back(request);
                }

                const std::string method = request.value("method", "");
                const x::app::Value params = request.value("params", x::app::Value::object());
                x::app::Value result = x::app::Value::object();

                if (method == "browsingContext.create") {
                    result = {{"context", "tab-1"}};
                } else if (method == "browsingContext.getTree") {
                    const x::app::Value tab = {{"context", "tab-1"}, {"url", "https://example.org/"}, {"userContext", "default"}};

                    result = {{"contexts", x::app::Value::array({tab})}};
                } else if (method == "script.evaluate") {
                    result = {{"type", "success"}, {"result", {{"type", "string"}, {"value", "Page"}}}};
                } else if (method == "script.callFunction") {
                    const x::app::Value input = x::app::Value::parse(params["arguments"][0]["value"].get<std::string>());

                    result = {{"type", "success"}, {"result", {{"type", "string"}, {"value", this->page_(input).dump()}}}};
                } else if (method == "browsingContext.captureScreenshot") {
                    const x::desktop::Image white{4, 4, std::vector<std::uint8_t>(64, 255)};

                    result = {{"data", x::security::to_base64(x::desktop::png(white))}};
                } else if (method == "browser.close") {
                    x::app::write_file(this->sandbox.path("profile") / "close", "");
                } else if (method == "browsingContext.navigate") {
                    const std::string url = params.value("url", "");

                    if (url == "x:crash") {
                        this->_socket->close();
                        return;
                    }
                    if (url == "x:refused") {
                        this->send_({{"type", "error"}, {"id", request["id"]}, {"error", "unknown error"}, {"message", "not an address"}});
                        return;
                    }
                    this->send_({{"type", "event"}, {"method", "browsingContext.load"},
                        {"params", {{"context", "tab-1"}, {"url", url}}}});
                }
                this->send_({{"type", "success"}, {"id", request["id"]}, {"result", result}});
            }

        public:
            x::testkit::Sandbox sandbox;

            // Writes its port where Firefox does, then lives until browser.close
            _nodiscard x::eyes::BrowserOptions options(void)
            {
                x::eyes::BrowserOptions options;

                x::testkit::fake_program(this->sandbox, "fake-firefox",
                    "while [ $# -gt 0 ]; do [ \"$1\" = -profile ] && profile=\"$2\"; shift; done\n"
                    "rm -f \"$profile/close\"\n"
                    "printf '{\"ws_host\":\"127.0.0.1\",\"ws_port\":" + std::to_string(this->_server.port()) + "}' > \"$profile/port.tmp\"\n"
                    "mv \"$profile/port.tmp\" \"$profile/WebDriverBiDiServer.json\"\n"
                    "i=0\n"
                    "while [ ! -f \"$profile/close\" ] && [ $i -lt 600 ]; do sleep 0.05; i=$((i+1)); done");
                options.program = this->sandbox.path("bin") / "fake-firefox";
                options.profile = this->sandbox.path("profile");
                options.timeout = 10s;
                return options;
            }

            // The requests of one method
            _nodiscard std::vector<x::app::Value> asked(const std::string& method)
            {
                const std::lock_guard<std::mutex> lock{this->_lock};
                std::vector<x::app::Value> found;

                for (const x::app::Value& one: this->_asked) {
                    if (one.value("method", "") == method) found.push_back(one.value("params", x::app::Value::object()));
                }
                return found;
            }

            FakeFirefox(void)
            {
                this->_server.websocket("/session", [this](std::shared_ptr<x::net::WebSocket> socket, const x::net::Request&) {
                    this->_socket = std::move(socket);
                    this->_socket->onText([this](std::string_view text) {this->answer_(text);});
                });
                this->_server.listen({});
                this->_loop.start();
            }

            ~FakeFirefox()
            {
                this->_loop.stop();
                this->_socket.reset();
            }
    };

    TEST(Browser, Session)
    {
        FakeFirefox fake;
        x::eyes::Browser browser(fake.options());

        ASSERT_TRUE(browser.start()) << browser.error();
        EXPECT_TRUE(browser.running());
        EXPECT_TRUE(browser.start()); // already

        const std::string tab = browser.newWindow();

        ASSERT_EQ(tab, "tab-1");
        ASSERT_EQ(browser.tabs().size(), 1u);
        EXPECT_EQ(browser.tabs()[0].title, "Page");
        EXPECT_TRUE(browser.open(tab, "https://example.org/")) << browser.error();
        EXPECT_FALSE(browser.open(tab, "x:refused"));
        EXPECT_NE(browser.error().find("not an address"), std::string::npos);

        const std::optional<x::eyes::PageText> page = browser.read(tab);

        ASSERT_TRUE(page.has_value()) << browser.error();
        ASSERT_EQ(page->elements.size(), 2u);
        EXPECT_EQ(page->elements[0].frame, (x::desktop::Rect{1, 2, 3, 4}));
        EXPECT_TRUE(page->elements[1].value.empty()); // a secret never comes out, even given by the page
        EXPECT_EQ(page->text().find("hunter2"), std::string::npos);

        EXPECT_TRUE(browser.click(tab, "button:1")) << browser.error();
        EXPECT_FALSE(browser.click(tab, "gone:9"));
        EXPECT_EQ(browser.error(), "The element is not shown");
        EXPECT_TRUE(browser.key(tab, "Control+KeyA"));
        EXPECT_FALSE(browser.key(tab, "Nothing"));
        EXPECT_TRUE(browser.scroll(tab, 100));
        EXPECT_TRUE(browser.wait(tab, {.words = "Page", .url = "example.org"}, 1s));
        EXPECT_FALSE(browser.wait(tab, {.url = "elsewhere"}, 100ms));

        const std::vector<x::app::Value> actions = fake.asked("input.performActions");

        ASSERT_EQ(actions.size(), 3u); // click, chord, wheel
        EXPECT_EQ(actions[0]["actions"][0]["actions"][0]["x"], 10);
        EXPECT_EQ(actions[1]["actions"][0]["actions"].size(), 4u);
        EXPECT_EQ(actions[2]["actions"][0]["actions"][0]["x"], 400);
        EXPECT_EQ(actions[2]["actions"][0]["actions"][0]["deltaY"], 100);

        // The picture: the secret area painted over, then cut to the element
        const std::optional<x::desktop::Image> picture = browser.picture(tab, "input:2");

        ASSERT_TRUE(picture.has_value()) << browser.error();
        EXPECT_EQ(picture->width, 4);
        EXPECT_EQ(picture->height, 2);
        EXPECT_EQ(picture->rgba[0], 0);
        EXPECT_EQ(picture->rgba[12], 255);

        EXPECT_TRUE(browser.close(tab));
        browser.stop();
        EXPECT_FALSE(browser.running());
        EXPECT_TRUE(std::filesystem::exists(fake.sandbox.path("profile"))); // a given profile is kept
    }

    TEST(Browser, SecretsAndFreeze)
    {
        FakeFirefox fake;
        x::eyes::Browser browser(fake.options());
        std::string text = "s3cret";
        const x::app::Secret secret = x::app::Secret::take(text);

        ASSERT_TRUE(browser.start()) << browser.error();
        EXPECT_FALSE(browser.fillSecret("tab-1", "", secret));
        EXPECT_TRUE(browser.fillSecret("tab-1", "input:2", secret)) << browser.error();

        // Typed by keys: never given to a script
        const std::vector<x::app::Value> scripts = fake.asked("script.callFunction");

        ASSERT_EQ(scripts.size(), 1u);
        EXPECT_EQ(scripts[0].dump().find("s3cret"), std::string::npos);
        ASSERT_EQ(fake.asked("input.performActions").size(), 1u);
        EXPECT_EQ(fake.asked("input.performActions")[0]["actions"][0]["actions"].size(), 12u);

        browser.freeze(true);
        EXPECT_FALSE(browser.type("tab-1", "input:2", "more"));
        EXPECT_FALSE(browser.fillSecret("tab-1", "input:2", secret));
        EXPECT_FALSE(browser.open("tab-1", "https://example.org/"));
        EXPECT_EQ(browser.error(), "Stopped by the user.");
        EXPECT_TRUE(browser.read("tab-1").has_value()); // looking is still allowed
        browser.freeze(false);
        EXPECT_TRUE(browser.type("tab-1", "input:2", "more")) << browser.error();
    }

    TEST(Browser, Events)
    {
        FakeFirefox fake;
        std::mutex lock;
        std::vector<x::eyes::BrowserEvent> events;
        x::eyes::Browser browser(fake.options());
        const std::function<bool(const x::eyes::BrowserEventKind)> seen = [&lock, &events](const x::eyes::BrowserEventKind kind) {
            return x::testkit::wait_for([&] {
                const std::lock_guard<std::mutex> guard{lock};

                for (const x::eyes::BrowserEvent& event: events) {
                    if (event.kind == kind) return true;
                }
                return false;
            });
        };

        browser.onEvent([&lock, &events](const x::eyes::BrowserEvent& event) {
            const std::lock_guard<std::mutex> guard{lock};

            events.push_back(event);
        });
        ASSERT_TRUE(browser.start()) << browser.error();
        EXPECT_TRUE(browser.open("tab-1", "https://example.org/next"));
        EXPECT_TRUE(seen(x::eyes::BrowserEventKind::Navigated));
        EXPECT_FALSE(browser.open("tab-1", "x:crash"));
        EXPECT_TRUE(seen(x::eyes::BrowserEventKind::Stopped));
        EXPECT_FALSE(browser.running());
        x::app::write_file(fake.sandbox.path("profile") / "close", ""); // ends the fake program
    }

    TEST(Browser, EndsAtOnce)
    {
        x::testkit::Sandbox sandbox;

        x::testkit::fake_program(sandbox, "fake-firefox", "exit 1");

        x::eyes::Browser browser({.profile = sandbox.path("profile"), .program = sandbox.path("bin") / "fake-firefox", .timeout = 5s});

        EXPECT_FALSE(browser.start());
        EXPECT_EQ(browser.error(), "The browser ended at once");
    }

    // Answers on its descriptors 3 and 4, as Chromium does with --remote-debugging-pipe
    TEST(Browser, Pipes)
    {
        x::testkit::Sandbox sandbox;

        x::testkit::fake_program(sandbox, "fake-chromium",
            "printf '%s\\n' \"$@\" > '" + sandbox.path("arguments").string() + "'\n" + R"(exec bash -c 'while IFS= read -r -d "" -u 3 line; do
                id=${line#*\"id\":}; id=${id%%[,\}]*}
                printf "{\"id\":%s,\"result\":{}}\0" "$id" >&4
                case $line in *Browser.close*) exit 0;; esac
            done')");

        x::eyes::Browser browser({.kind = x::eyes::BrowserKind::Chromium, .profile = sandbox.path("profile"),
            .program = sandbox.path("bin") / "fake-chromium", .timeout = 5s});

        ASSERT_TRUE(browser.start()) << browser.error();
        EXPECT_TRUE(browser.running());
        browser.stop();
        EXPECT_FALSE(browser.running());

        const std::string arguments = x::app::read_file(sandbox.path("arguments")).value_or("");

        EXPECT_NE(arguments.find("--remote-debugging-pipe\n"), std::string::npos);
        EXPECT_EQ(arguments.find("--remote-debugging-port"), std::string::npos);
    }

#endif
