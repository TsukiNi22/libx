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
##  @file Bidi.cpp

File Description:
##  Driver of Firefox by WebDriver BiDi
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>

#include "x/security/crypto/bytes.hpp"
#include "x/eyes/browser/Driver.hpp"
#include <mutex>
#include <set>

//----------------------------------------------------------------//
/* DEFINE */
#define X_EYES_WORLD "x-eyes"

//----------------------------------------------------------------//
/* CLASS */
class BidiDriver: public x::eyes::Driver {
    private:
        x::eyes::Channel& _channel;
        std::chrono::milliseconds _timeout;
        x::eyes::Driver::Emit _emit;
        std::mutex _mutex;
        std::set<std::string> _isolated; // user contexts made here

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<x::app::Value> ask_(const std::string& method, x::app::Value params, std::string& error);
        _nodiscard bool act_(const std::string& tab, x::app::Value source, std::string& error);

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool attach(const std::filesystem::path& downloads, std::string& error) override;
        _nodiscard std::string newWindow(const bool isolated, std::string& error) override;
        _nodiscard bool close(const std::string& tab, std::string& error) override;
        _nodiscard std::optional<std::vector<x::eyes::Tab>> tabs(std::string& error) override;
        _nodiscard bool navigate(const std::string& tab, const std::string& url, std::string& error) override;
        _nodiscard std::optional<std::string> evaluate(const std::string& tab, std::string_view function, const std::string& input,
            std::string& error) override;
        _nodiscard bool click(const std::string& tab, const int x, const int y, std::string& error) override;
        _nodiscard bool wheel(const std::string& tab, const int x, const int y, const int dy, std::string& error) override;
        _nodiscard bool insert(const std::string& tab, std::string_view text, std::string& error) override;
        _nodiscard bool press(const std::string& tab, const x::eyes::KeyChord& chord, std::string& error) override;
        _nodiscard std::optional<std::string> screenshot(const std::string& tab, std::string& error) override;
        void event(const std::string& method, const x::app::Value& params, const std::string& session) override;
        void stop(void) override;

        // ---------- Constructor --------- //
        BidiDriver(x::eyes::Channel& channel, const std::chrono::milliseconds timeout, x::eyes::Driver::Emit emit):
            _channel{channel}, _timeout{timeout}, _emit{std::move(emit)} { /* Nothing */ };
};

_nodiscard static std::string string_of(const x::app::Value& object, const char* key)
{
    if (!object.is_object()) return {};

    const auto found = object.find(key);

    return found != object.end() && found->is_string() ? found->get<std::string>() : std::string{};
}

std::optional<x::app::Value> BidiDriver::ask_(const std::string& method, x::app::Value params, std::string& error)
{
    x::eyes::Answer answer = this->_channel.call(method, std::move(params), this->_timeout);

    if (answer.done) return std::move(answer.result);
    error = std::move(answer.error);
    return std::nullopt;
}

bool BidiDriver::act_(const std::string& tab, x::app::Value source, std::string& error)
{
    x::app::Value actions = x::app::Value::array();

    actions.push_back(std::move(source));
    return this->ask_("input.performActions", {{"context", tab}, {"actions", std::move(actions)}}, error).has_value();
}

bool BidiDriver::attach(const std::filesystem::path& downloads, std::string& error)
{
    // Dialogs are dismissed: one left open would stop every script of its page
    const x::app::Value capabilities = {{"alwaysMatch", {{"unhandledPromptBehavior", {{"default", "dismiss"}}}}}};

    static_cast<void>(downloads); // set by the preferences of the profile
    if (!this->ask_("session.new", {{"capabilities", capabilities}}, error)) return false;
    return this->ask_("session.subscribe", {{"events", {"browsingContext.contextCreated", "browsingContext.contextDestroyed",
        "browsingContext.load", "browsingContext.fragmentNavigated", "browsingContext.downloadWillBegin",
        "browsingContext.userPromptOpened"}}}, error).has_value();
}

std::string BidiDriver::newWindow(const bool isolated, std::string& error)
{
    x::app::Value params = {{"type", "window"}};

    if (isolated) {
        const std::optional<x::app::Value> made = this->ask_("browser.createUserContext", x::app::Value::object(), error);

        if (!made) return {};

        const std::string context = string_of(*made, "userContext");
        const std::lock_guard<std::mutex> lock{this->_mutex};

        this->_isolated.insert(context);
        params["userContext"] = context;
    }

    const std::optional<x::app::Value> created = this->ask_("browsingContext.create", std::move(params), error);

    return created ? string_of(*created, "context") : std::string{};
}

bool BidiDriver::close(const std::string& tab, std::string& error)
{
    std::string alone; // the isolated context this tab was the last of
    std::string context;
    std::size_t shared = 0;
    const std::optional<x::app::Value> tree = this->ask_("browsingContext.getTree", {{"maxDepth", 0}}, error);

    if (!tree) return false;
    for (const x::app::Value& one: tree->value("contexts", x::app::Value::array())) {
        if (string_of(one, "context") == tab) context = string_of(one, "userContext");
    }
    for (const x::app::Value& one: tree->value("contexts", x::app::Value::array())) {
        if (string_of(one, "userContext") == context) shared++;
    }
    {
        const std::lock_guard<std::mutex> lock{this->_mutex};

        if (shared == 1 && this->_isolated.erase(context) > 0) alone = context;
    }
    if (!this->ask_("browsingContext.close", {{"context", tab}}, error)) return false;
    if (!alone.empty()) return this->ask_("browser.removeUserContext", {{"userContext", alone}}, error).has_value();
    return true;
}

std::optional<std::vector<x::eyes::Tab>> BidiDriver::tabs(std::string& error)
{
    const std::optional<x::app::Value> tree = this->ask_("browsingContext.getTree", {{"maxDepth", 0}}, error);
    std::vector<x::eyes::Tab> result;

    if (!tree) return std::nullopt;
    for (const x::app::Value& one: tree->value("contexts", x::app::Value::array())) {
        x::eyes::Tab tab{string_of(one, "context"), string_of(one, "url"), "", false};
        std::string ignored;
        const std::optional<x::app::Value> title = this->ask_("script.evaluate", {{"expression", "document.title"},
            {"target", {{"context", tab.id}, {"sandbox", X_EYES_WORLD}}}, {"awaitPromise", false}}, ignored);

        if (title && title->contains("result")) tab.title = string_of((*title)["result"], "value");
        {
            const std::lock_guard<std::mutex> lock{this->_mutex};

            tab.isolated = this->_isolated.contains(string_of(one, "userContext"));
        }
        result.push_back(std::move(tab));
    }
    return result;
}

bool BidiDriver::navigate(const std::string& tab, const std::string& url, std::string& error)
{
    return this->ask_("browsingContext.navigate", {{"context", tab}, {"url", url}, {"wait", "interactive"}}, error).has_value();
}

std::optional<std::string> BidiDriver::evaluate(const std::string& tab, std::string_view function, const std::string& input, std::string& error)
{
    x::app::Value arguments = x::app::Value::array();

    arguments.push_back(x::app::Value{{"type", "string"}, {"value", input}});

    const std::optional<x::app::Value> answer = this->ask_("script.callFunction", {{"functionDeclaration", std::string{function}},
        {"target", {{"context", tab}, {"sandbox", X_EYES_WORLD}}}, {"arguments", std::move(arguments)}, {"awaitPromise", false},
        {"resultOwnership", "none"}}, error);

    if (!answer) return std::nullopt;
    if (string_of(*answer, "type") != "success" || !answer->contains("result")) {
        error = "The page could not be read";
        return std::nullopt;
    }
    return string_of((*answer)["result"], "value");
}

bool BidiDriver::click(const std::string& tab, const int x, const int y, std::string& error)
{
    return this->act_(tab, {{"type", "pointer"}, {"id", "mouse"}, {"actions", {
        {{"type", "pointerMove"}, {"x", x}, {"y", y}},
        {{"type", "pointerDown"}, {"button", 0}},
        {{"type", "pointerUp"}, {"button", 0}},
    }}}, error);
}

bool BidiDriver::wheel(const std::string& tab, const int x, const int y, const int dy, std::string& error)
{
    return this->act_(tab, {{"type", "wheel"}, {"id", "wheel"}, {"actions", {
        {{"type", "scroll"}, {"x", x}, {"y", y}, {"deltaX", 0}, {"deltaY", dy}},
    }}}, error);
}

bool BidiDriver::insert(const std::string& tab, std::string_view text, std::string& error)
{
    x::app::Value keys = x::app::Value::array();

    for (std::size_t i = 0; i < text.size();) {
        // One action per character of UTF-8, a line break is the Enter key
        std::size_t size = 1;

        while (i + size < text.size() && (static_cast<unsigned char>(text[i + size]) & 0xC0) == 0x80) size++;

        const std::string_view character = text.substr(i, size);

        i += size;
        if (character == "\r") continue;

        const std::string value = character == "\n" ? "\uE007" : std::string{character};

        keys.push_back(x::app::Value{{"type", "keyDown"}, {"value", value}});
        keys.push_back(x::app::Value{{"type", "keyUp"}, {"value", value}});
    }
    if (keys.empty()) return true;
    return this->act_(tab, {{"type", "key"}, {"id", "keyboard"}, {"actions", std::move(keys)}}, error);
}

bool BidiDriver::press(const std::string& tab, const x::eyes::KeyChord& chord, std::string& error)
{
    x::app::Value keys = x::app::Value::array();

    for (const x::eyes::Key& modifier: chord.modifiers) keys.push_back(x::app::Value{{"type", "keyDown"}, {"value", modifier.webdriver}});
    keys.push_back(x::app::Value{{"type", "keyDown"}, {"value", chord.key.webdriver}});
    keys.push_back(x::app::Value{{"type", "keyUp"}, {"value", chord.key.webdriver}});
    for (auto modifier = chord.modifiers.rbegin(); modifier != chord.modifiers.rend(); modifier++) {
        keys.push_back(x::app::Value{{"type", "keyUp"}, {"value", modifier->webdriver}});
    }
    return this->act_(tab, {{"type", "key"}, {"id", "keyboard"}, {"actions", std::move(keys)}}, error);
}

std::optional<std::string> BidiDriver::screenshot(const std::string& tab, std::string& error)
{
    const std::optional<x::app::Value> answer = this->ask_("browsingContext.captureScreenshot", {{"context", tab}}, error);

    if (!answer) return std::nullopt;

    const std::optional<x::security::Bytes> bytes = x::security::from_base64(string_of(*answer, "data"));

    if (!bytes || bytes->empty()) {
        error = "The browser gave no picture";
        return std::nullopt;
    }
    return *bytes;
}

void BidiDriver::event(const std::string& method, const x::app::Value& params, const std::string& session)
{
    const std::string context = string_of(params, "context");

    static_cast<void>(session); // of CDP
    if (method == "browsingContext.contextCreated") {
        if (params.is_object() && params.contains("parent") && params["parent"].is_string()) return; // a frame
        this->_emit({x::eyes::BrowserEventKind::TabOpened, context, string_of(params, "url")});
    } else if (method == "browsingContext.contextDestroyed") {
        if (params.is_object() && params.contains("parent") && params["parent"].is_string()) return;
        this->_emit({x::eyes::BrowserEventKind::TabClosed, context, ""});
    } else if (method == "browsingContext.load" || method == "browsingContext.fragmentNavigated") {
        this->_emit({x::eyes::BrowserEventKind::Navigated, context, string_of(params, "url")});
    } else if (method == "browsingContext.downloadWillBegin") {
        this->_emit({x::eyes::BrowserEventKind::Download, context, string_of(params, "suggestedFilename")});
    } else if (method == "browsingContext.userPromptOpened") {
        this->_emit({x::eyes::BrowserEventKind::Dialog, context, string_of(params, "message")});
    }
}

void BidiDriver::stop(void) // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    this->_channel.post("browser.close", x::app::Value::object());
}

// xstyle: ignore-next 1 CPP-SINGLE-STATEMENT (what it uses is private to this file)
std::unique_ptr<x::eyes::Driver> x::eyes::make_bidi_driver(x::eyes::Channel& channel, const std::chrono::milliseconds timeout,
    x::eyes::Driver::Emit emit)
{
    return std::make_unique<BidiDriver>(channel, timeout, std::move(emit));
}
