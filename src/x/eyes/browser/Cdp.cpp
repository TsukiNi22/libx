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
##  @file Cdp.cpp

File Description:
##  Driver of Chromium by the DevTools protocol
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>

#include "x/security/crypto/bytes.hpp"
#include "x/eyes/browser/Driver.hpp"
#include <mutex>
#include <map>
#include <set>

//----------------------------------------------------------------//
/* DEFINE */
#define X_EYES_WORLD "x-eyes"

//----------------------------------------------------------------//
/* STRUCT */
// What is kept of a tab attached to
struct Page {
    std::string session;
    std::int64_t world = 0; // execution context of the isolated world, 0: to make
};

//----------------------------------------------------------------//
/* CLASS */
class CdpDriver: public x::eyes::Driver {
    private:
        x::eyes::Channel& _channel;
        std::chrono::milliseconds _timeout;
        x::eyes::Driver::Emit _emit;
        std::mutex _mutex;
        std::map<std::string, Page> _pages; // <tab, session>
        std::set<std::string> _isolated; // browser contexts made here
        std::string _downloads;
        std::map<std::string, std::string> _urls; // <tab, address>, to tell a navigation once

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<x::app::Value> query(const std::string& method, x::app::Value params, std::string& error,
            const std::string& session = ""); // xstyle: ignore CPP-MEMBER-NAME (a parameter of the line above, not a member)
        _nodiscard std::string attach(const std::string& tab, std::string& error);
        _nodiscard std::int64_t world_(const std::string& tab, const std::string& session, std::string& error);
        _nodiscard bool send_(const std::string& tab, const std::string& method, x::app::Value params, std::string& error);
        _nodiscard std::string tabOf_(const std::string& session);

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
        CdpDriver(x::eyes::Channel& channel, const std::chrono::milliseconds timeout, x::eyes::Driver::Emit emit):
            _channel{channel}, _timeout{timeout}, _emit{std::move(emit)} { /* Nothing */ };
};

_nodiscard static std::string string_of(const x::app::Value& object, const char* key)
{
    if (!object.is_object()) return {};

    const auto found = object.find(key);

    return found != object.end() && found->is_string() ? found->get<std::string>() : std::string{};
}

std::optional<x::app::Value> CdpDriver::query(const std::string& method, x::app::Value params, std::string& error, const std::string& session)
{
    x::eyes::Answer answer = this->_channel.call(method, std::move(params), this->_timeout, session);

    if (answer.done) return std::move(answer.result);
    error = std::move(answer.error);
    return std::nullopt;
}

std::string CdpDriver::attach(const std::string& tab, std::string& error)
{
    {
        const std::lock_guard<std::mutex> lock{this->_mutex};
        const auto found = this->_pages.find(tab);

        if (found != this->_pages.end()) return found->second.session;
    }

    const std::optional<x::app::Value> attached = this->query("Target.attachToTarget", {{"targetId", tab}, {"flatten", true}}, error);

    if (!attached) return {};

    const std::string session = string_of(*attached, "sessionId");

    if (!this->query("Page.enable", x::app::Value::object(), error, session)) return {};

    const std::lock_guard<std::mutex> lock{this->_mutex};

    this->_pages[tab] = {session, 0};
    return session;
}

std::int64_t CdpDriver::world_(const std::string& tab, const std::string& session, std::string& error)
{
    {
        const std::lock_guard<std::mutex> lock{this->_mutex};

        if (this->_pages[tab].world != 0) return this->_pages[tab].world;
    }

    const std::optional<x::app::Value> tree = this->query("Page.getFrameTree", x::app::Value::object(), error, session);

    if (!tree || !tree->contains("frameTree") || !(*tree)["frameTree"].contains("frame")) return 0;

    const std::optional<x::app::Value> made = this->query("Page.createIsolatedWorld",
        {{"frameId", string_of((*tree)["frameTree"]["frame"], "id")}, {"worldName", X_EYES_WORLD}}, error, session);

    if (!made || !made->contains("executionContextId")) return 0;

    const std::lock_guard<std::mutex> lock{this->_mutex};

    this->_pages[tab].world = (*made)["executionContextId"].get<std::int64_t>();
    return this->_pages[tab].world;
}

bool CdpDriver::send_(const std::string& tab, const std::string& method, x::app::Value params, std::string& error)
{
    const std::string session = this->attach(tab, error);

    return !session.empty() && this->query(method, std::move(params), error, session).has_value();
}

std::string CdpDriver::tabOf_(const std::string& session)
{
    const std::lock_guard<std::mutex> lock{this->_mutex};

    for (const auto& [tab, page]: this->_pages) {
        if (page.session == session) return tab;
    }
    return {};
}

bool CdpDriver::attach(const std::filesystem::path& downloads, std::string& error)
{
    const std::u8string folder = downloads.u8string();

    this->_downloads = std::string{folder.begin(), folder.end()};
    if (!this->query("Target.setDiscoverTargets", {{"discover", true}}, error)) return false;
    return this->query("Browser.setDownloadBehavior", {{"behavior", "allow"}, {"downloadPath", this->_downloads},
        {"eventsEnabled", true}}, error).has_value();
}

std::string CdpDriver::newWindow(const bool isolated, std::string& error)
{
    x::app::Value params = {{"url", "about:blank"}, {"newWindow", true}};

    if (isolated) {
        const std::optional<x::app::Value> made = this->query("Target.createBrowserContext", x::app::Value::object(), error);

        if (!made) return {};

        const std::string context = string_of(*made, "browserContextId");

        if (!this->query("Browser.setDownloadBehavior", {{"behavior", "allow"}, {"browserContextId", context},
            {"downloadPath", this->_downloads}, {"eventsEnabled", true}}, error)) return {};

        const std::lock_guard<std::mutex> lock{this->_mutex};

        this->_isolated.insert(context);
        params["browserContextId"] = context;
    }

    const std::optional<x::app::Value> created = this->query("Target.createTarget", std::move(params), error);

    if (!created) return {};

    const std::string tab = string_of(*created, "targetId");

    return this->attach(tab, error).empty() ? std::string{} : tab;
}

bool CdpDriver::close(const std::string& tab, std::string& error)
{
    const std::optional<x::app::Value> targets = this->query("Target.getTargets", x::app::Value::object(), error);
    std::string context;
    std::size_t shared = 0;
    bool alone = false;

    if (!targets) return false;

    const x::app::Value list = targets->value("targetInfos", x::app::Value::array());

    for (const x::app::Value& one: list) {
        if (string_of(one, "targetId") == tab) context = string_of(one, "browserContextId");
    }
    for (const x::app::Value& one: list) {
        if (string_of(one, "type") == "page" && string_of(one, "browserContextId") == context) shared++;
    }
    {
        const std::lock_guard<std::mutex> lock{this->_mutex};

        alone = shared == 1 && this->_isolated.erase(context) > 0;
    }
    if (!this->query("Target.closeTarget", {{"targetId", tab}}, error)) return false;
    if (alone) return this->query("Target.disposeBrowserContext", {{"browserContextId", context}}, error).has_value();
    return true;
}

std::optional<std::vector<x::eyes::Tab>> CdpDriver::tabs(std::string& error)
{
    const std::optional<x::app::Value> targets = this->query("Target.getTargets", x::app::Value::object(), error);
    std::vector<x::eyes::Tab> result;

    if (!targets) return std::nullopt;

    const std::lock_guard<std::mutex> lock{this->_mutex};

    for (const x::app::Value& one: targets->value("targetInfos", x::app::Value::array())) {
        if (string_of(one, "type") != "page") continue;
        result.push_back({string_of(one, "targetId"), string_of(one, "url"), string_of(one, "title"),
            this->_isolated.contains(string_of(one, "browserContextId"))});
    }
    return result;
}

bool CdpDriver::navigate(const std::string& tab, const std::string& url, std::string& error)
{
    const std::string session = this->attach(tab, error);

    if (session.empty()) return false;

    const std::optional<x::app::Value> answer = this->query("Page.navigate", {{"url", url}}, error, session);

    if (!answer) return false;
    error = string_of(*answer, "errorText");
    {
        const std::lock_guard<std::mutex> lock{this->_mutex};

        this->_pages[tab].world = 0;
    }
    return error.empty();
}

std::optional<std::string> CdpDriver::evaluate(const std::string& tab, std::string_view function, const std::string& input, std::string& error)
{
    const std::string session = this->attach(tab, error);

    if (session.empty()) return std::nullopt;

    // The world is gone with each new document: made again once
    for (int attempt = 0; attempt < 2; attempt++) {
        const std::int64_t world = this->world_(tab, session, error);

        if (world == 0) return std::nullopt;

        x::app::Value arguments = x::app::Value::array();

        arguments.push_back(x::app::Value{{"value", input}});

        const std::optional<x::app::Value> answer = this->query("Runtime.callFunctionOn", {{"functionDeclaration", std::string{function}},
            {"executionContextId", world}, {"arguments", std::move(arguments)}, {"returnByValue", true}}, error, session);

        if (answer && !answer->contains("exceptionDetails") && answer->contains("result")) return string_of((*answer)["result"], "value");
        if (answer) {
            error = "The page could not be read";
            return std::nullopt;
        }

        const std::lock_guard<std::mutex> lock{this->_mutex};

        this->_pages[tab].world = 0;
    }
    return std::nullopt;
}

bool CdpDriver::click(const std::string& tab, const int x, const int y, std::string& error)
{
    if (!this->send_(tab, "Input.dispatchMouseEvent", {{"type", "mouseMoved"}, {"x", x}, {"y", y}}, error)) return false;
    for (const char* type: {"mousePressed", "mouseReleased"}) {
        if (!this->send_(tab, "Input.dispatchMouseEvent", {{"type", type}, {"x", x}, {"y", y}, {"button", "left"}, {"clickCount", 1}}, error)) {
            return false;
        }
    }
    return true;
}

bool CdpDriver::wheel(const std::string& tab, const int x, const int y, const int dy, std::string& error)
{
    return this->send_(tab, "Input.dispatchMouseEvent", {{"type", "mouseWheel"}, {"x", x}, {"y", y}, {"deltaX", 0}, {"deltaY", dy}}, error);
}

bool CdpDriver::insert(const std::string& tab, std::string_view text, std::string& error)
{
    if (text.empty()) return true;
    return this->send_(tab, "Input.insertText", {{"text", std::string{text}}}, error);
}

bool CdpDriver::press(const std::string& tab, const x::eyes::KeyChord& chord, std::string& error)
{
    x::app::Value down = {{"type", chord.key.text.empty() ? "rawKeyDown" : "keyDown"}, {"code", chord.key.code}, {"key", chord.key.key},
        {"windowsVirtualKeyCode", chord.key.virtualKey}, {"modifiers", chord.mask}};
    const x::app::Value up = {{"type", "keyUp"}, {"code", chord.key.code}, {"key", chord.key.key},
        {"windowsVirtualKeyCode", chord.key.virtualKey}, {"modifiers", chord.mask}};
    int held = 0;

    if (!chord.key.text.empty()) down["text"] = chord.key.text;
    for (const x::eyes::Key& modifier: chord.modifiers) {
        held |= modifier.key == "Alt" ? 1 : modifier.key == "Control" ? 2 : modifier.key == "Meta" ? 4 : 8;
        if (!this->send_(tab, "Input.dispatchKeyEvent", {{"type", "rawKeyDown"}, {"code", modifier.code}, {"key", modifier.key},
            {"windowsVirtualKeyCode", modifier.virtualKey}, {"modifiers", held}}, error)) return false;
    }
    if (!this->send_(tab, "Input.dispatchKeyEvent", std::move(down), error)) return false;
    if (!this->send_(tab, "Input.dispatchKeyEvent", up, error)) return false;
    for (auto modifier = chord.modifiers.rbegin(); modifier != chord.modifiers.rend(); modifier++) {
        if (!this->send_(tab, "Input.dispatchKeyEvent", {{"type", "keyUp"}, {"code", modifier->code}, {"key", modifier->key},
            {"windowsVirtualKeyCode", modifier->virtualKey}}, error)) return false;
    }
    return true;
}

std::optional<std::string> CdpDriver::screenshot(const std::string& tab, std::string& error)
{
    const std::string session = this->attach(tab, error);

    if (session.empty()) return std::nullopt;

    const std::optional<x::app::Value> answer = this->query("Page.captureScreenshot", {{"format", "png"}}, error, session);

    if (!answer) return std::nullopt;

    const std::optional<x::security::Bytes> bytes = x::security::from_base64(string_of(*answer, "data"));

    if (!bytes || bytes->empty()) {
        error = "The browser gave no picture";
        return std::nullopt;
    }
    return *bytes;
}

void CdpDriver::event(const std::string& method, const x::app::Value& params, const std::string& session)
{
    if (method == "Page.javascriptDialogOpening") {
        // Dismissed at once: left open it would stop every script of its page
        this->_channel.post("Page.handleJavaScriptDialog", {{"accept", false}}, session);
        this->_emit({x::eyes::BrowserEventKind::Dialog, this->tabOf_(session), string_of(params, "message")});
    } else if (method == "Target.targetCreated" || method == "Target.targetInfoChanged") {
        if (!params.is_object() || !params.contains("targetInfo") || string_of(params["targetInfo"], "type") != "page") return;

        const std::string tab = string_of(params["targetInfo"], "targetId");
        const std::string url = string_of(params["targetInfo"], "url");
        bool moved = false;

        {
            const std::lock_guard<std::mutex> lock{this->_mutex};
            std::string& last = this->_urls[tab];

            moved = method == "Target.targetInfoChanged" && last != url;
            last = url;
        }
        if (method == "Target.targetCreated") this->_emit({x::eyes::BrowserEventKind::TabOpened, tab, url});
        else if (moved) this->_emit({x::eyes::BrowserEventKind::Navigated, tab, url});
    } else if (method == "Target.targetDestroyed") {
        const std::string tab = string_of(params, "targetId");

        {
            const std::lock_guard<std::mutex> lock{this->_mutex};

            this->_pages.erase(tab);
            if (this->_urls.erase(tab) == 0) return; // not a page
        }
        this->_emit({x::eyes::BrowserEventKind::TabClosed, tab, ""});
    } else if (method == "Browser.downloadWillBegin") {
        this->_emit({x::eyes::BrowserEventKind::Download, "", string_of(params, "suggestedFilename")});
    }
}

void CdpDriver::stop(void) // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    this->_channel.post("Browser.close", x::app::Value::object());
}

// xstyle: ignore-next 1 CPP-SINGLE-STATEMENT (what it uses is private to this file)
std::unique_ptr<x::eyes::Driver> x::eyes::make_cdp_driver(x::eyes::Channel& channel, const std::chrono::milliseconds timeout,
    x::eyes::Driver::Emit emit)
{
    return std::make_unique<CdpDriver>(channel, timeout, std::move(emit));
}
