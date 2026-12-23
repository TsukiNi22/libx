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
##  @file page.cpp

File Description:
##  The page: scripts run in it, what it shows and what its accessibility lacks
\**************************************************************/

#define _Attribute
#define _Exception
#define _SManip
#include <utils/utils.hpp>
#include "x/testkit/web/Browser.hpp"
#include <functional>
#include <fstream>
#include <thread>

//----------------------------------------------------------------//
/* DEFINE */
static constexpr std::chrono::milliseconds STEP{20}; // between two looks

// Errors of the page, when it does not collect them itself (x.js does, from its first script)
static constexpr std::string_view COLLECT = R"js(
const page = window.wrappedJSObject || window;
if (!page.__xErrors) {
    page.__xErrors = [];
    window.addEventListener("error", event => page.__xErrors.push(String(event.message)));
    window.addEventListener("unhandledrejection", event => page.__xErrors.push(String(event.reason)));
}
)js";

static constexpr std::string_view ERRORS = "const page = window.wrappedJSObject || window; return Array.from(page.__xErrors || []);";

static constexpr std::string_view VISIBLE = R"js(
const node = document.querySelector(arguments[0]);
return !!node && node.getClientRects().length > 0 && getComputedStyle(node).visibility !== "hidden";
)js";

// What a screen reader reads: label, title, content; the content of a field is its value, not its name
static constexpr std::string_view UNNAMED = R"js(
const filled = text => !!text && text.trim() !== "";
const named = node => filled(node.getAttribute("aria-label")) || filled(node.getAttribute("title"))
    || Array.from(node.labels || []).some(label => filled(label.textContent))
    || (node.getAttribute("aria-labelledby") || "").split(/\s+/).some(id => id && filled(document.getElementById(id)?.textContent))
    || (["button", "submit", "reset"].includes(node.type) && filled(node.value))
    || (!["INPUT", "SELECT", "TEXTAREA"].includes(node.tagName) && (filled(node.textContent) || !!node.querySelector("img[alt]:not([alt=''])")));
const focusable = "a[href], button, input:not([type=hidden]), select, textarea, summary, [tabindex]:not([tabindex='-1'])";
return Array.from(document.querySelectorAll(focusable))
    .filter(node => node.getClientRects().length > 0 && !named(node))
    .map(node => node.outerHTML.slice(0, 200));
)js";

static constexpr std::string_view FOCUSED = R"js(
const node = document.activeElement;
if (!node || node === document.body) return "";
return node.id || node.getAttribute("aria-label") || node.textContent.trim() || node.tagName.toLowerCase();
)js";

// Looks until `seen` says yes or the time is over
static bool until(const std::function<bool(void)>& seen, const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;

    while (true) {
        if (seen()) return true;
        // Too late
        if (std::chrono::steady_clock::now() >= end) return false;
        std::this_thread::sleep_for(STEP);
    }
}

void x::testkit::Browser::open(std::string_view url)
{
    (void)this->_marionette->call("WebDriver:Navigate", {{"url", url}});
    (void)this->execute(COLLECT);
}

x::app::Value x::testkit::Browser::execute(std::string_view script, const x::app::Value& arguments)
{
    if (!arguments.is_array())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Browser: the arguments of a script are an array");

    // sandbox null: the globals of the page are the ones of the script
    x::app::Value result = this->_marionette->call("WebDriver:ExecuteScript", {{"script", script}, {"args", arguments}, {"sandbox", nullptr}});
    return result.is_object() ? std::move(result["value"]) : x::app::Value{};
}

void x::testkit::Browser::screenshot(const std::filesystem::path& file)
{
    const x::app::Value result = this->_marionette->call("WebDriver:TakeScreenshot", {{"full", true}, {"hash", false}});
    const std::string image = utils::smanip::codec::Base64Codec{}.decode(result.value("value", ""));
    std::ofstream out(file, std::ios::binary);

    out.write(image.data(), static_cast<std::streamsize>(image.size()));
    out.close();
    if (image.empty() || !out)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "Browser: can not write: " + file.string());
}

bool x::testkit::Browser::exists(std::string_view selector)
{
    return this->execute("return document.querySelector(arguments[0]) !== null;", {selector}) == true;
}

std::string x::testkit::Browser::text(std::string_view selector)
{
    return this->_marionette->call("WebDriver:GetElementText", {{"id", this->element_(selector)}}).value("value", "");
}

bool x::testkit::Browser::waitFor(std::string_view selector, const std::chrono::milliseconds timeout)
{
    return until([this, selector](void) {return this->execute(VISIBLE, {selector}) == true;}, timeout);
}

bool x::testkit::Browser::waitText(std::string_view text, const std::chrono::milliseconds timeout)
{
    return until([this, text](void) {
        return this->execute("return !!document.body && document.body.innerText.includes(arguments[0]);", {text}) == true;
    }, timeout);
}

static std::vector<std::string> strings_of(const x::app::Value& list)
{
    std::vector<std::string> strings;

    for (const x::app::Value& item: list)
        strings.push_back(item.is_string() ? item.get<std::string>() : item.dump());
    return strings;
}

std::vector<std::string> x::testkit::Browser::errors(void) // xstyle: ignore CPP-SINGLE-STATEMENT (uses helpers private to this file)
{
    return strings_of(this->execute(ERRORS));
}

std::vector<std::string> x::testkit::Browser::unnamed(void) // xstyle: ignore CPP-SINGLE-STATEMENT (uses helpers private to this file)
{
    return strings_of(this->execute(UNNAMED));
}

std::vector<std::string> x::testkit::Browser::tabOrder(const std::size_t steps)
{
    std::vector<std::string> order;

    for (std::size_t i = 0; i < steps; ++i) {
        this->press("Tab");
        const x::app::Value focused = this->execute(FOCUSED);
        order.push_back(focused.is_string() ? focused.get<std::string>() : "");
    }
    return order;
}
