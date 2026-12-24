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
##  @file actions.cpp

File Description:
##  Reading and acting on a page of the browser
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>

#include "x/eyes/browser/Impl.hpp"
#include "x/eyes/browser/page.hpp"
#include "x/eyes/browser/keys.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <thread>

//----------------------------------------------------------------//
/* DEFINE */
#define X_EYES_WAIT std::chrono::milliseconds(100)

std::optional<x::app::Value> x::eyes::Browser::Impl::script(x::eyes::BrowserSession& run, std::string_view tab, const x::app::Value& arguments)
{
    std::string error;
    const std::optional<std::string> answer = run.driver->evaluate(std::string{tab}, x::eyes::page_script(),
        arguments.dump(-1, ' ', false, x::app::Value::error_handler_t::replace), error);

    if (!answer) {
        this->fail(error);
        return std::nullopt;
    }

    x::app::Value result = x::app::Value::parse(*answer, nullptr, false);

    if (!result.is_object()) {
        this->fail("The page could not be read");
        return std::nullopt;
    }
    if (result.contains("error") && result["error"].is_string()) {
        this->fail(result["error"].get<std::string>());
        return std::nullopt;
    }
    return result;
}

_nodiscard static x::desktop::Rect rect_of(const x::app::Value& box, const double scale = 1.0)
{
    if (!box.is_array() || box.size() != 4) return {};

    // xstyle: ignore-next 1 CPP-AUTO (a lambda has no type to write)
    const auto number = [&box, scale](const std::size_t index) {
        return box[index].is_number() ? static_cast<int>(box[index].get<double>() * scale + 0.5) : 0;
    };

    return {number(0), number(1), number(2), number(3)};
}

std::optional<x::eyes::PageText> x::eyes::Browser::read(std::string_view tab, const x::desktop::ReadOptions& options)
{
    const std::shared_ptr<x::eyes::BrowserSession> run = this->_impl->use(false);

    if (!run) return std::nullopt;
    try {
        const std::optional<x::app::Value> answer = this->_impl->script(*run, tab, {{"op", "read"},
            {"interactive", options.interactive}, {"limit", options.limit}, {"depth", options.depth}, {"words", options.words}});

        if (!answer) return std::nullopt;

        x::eyes::PageText page;

        page.url = answer->value("url", "");
        page.title = answer->value("title", "");
        page.truncated = answer->value("truncated", false);
        for (const x::app::Value& one: answer->value("elements", x::app::Value::array())) {
            x::desktop::Element element;

            element.ref = one.value("ref", "");
            element.role = one.value("role", "");
            element.name = one.value("name", "");
            element.value = one.value("value", "");
            element.frame = rect_of(one.value("frame", x::app::Value::array()));
            element.focused = one.value("focused", false);
            element.enabled = one.value("enabled", true);
            element.secret = one.value("secret", false);
            element.depth = one.value("depth", 0);
            // Held here too: a secret never leaves with its value
            if (element.secret) element.value.clear();
            if (page.elements.size() >= options.limit) {
                page.truncated = true;
                break;
            }
            page.elements.push_back(std::move(element));
        }
        return page;
    } catch (const std::exception&) {
        this->_impl->fail("The page gave an unexpected answer");
        return std::nullopt;
    }
}

bool x::eyes::Browser::click(std::string_view tab, std::string_view ref)
{
    const std::shared_ptr<x::eyes::BrowserSession> run = this->_impl->use(true);
    std::string error;

    if (!run) return false;

    const std::optional<x::app::Value> place = this->_impl->script(*run, tab, {{"op", "locate"}, {"ref", std::string{ref}}});

    if (!place) return false;
    if (!place->contains("x") || !(*place)["x"].is_number() || !place->contains("y") || !(*place)["y"].is_number()) {
        return this->_impl->fail("The element was not found");
    }
    if (run->driver->click(std::string{tab}, (*place)["x"].get<int>(), (*place)["y"].get<int>(), error)) return true;
    return this->_impl->fail(error);
}

bool x::eyes::Browser::type(std::string_view tab, std::string_view ref, std::string_view text)
{
    const std::shared_ptr<x::eyes::BrowserSession> run = this->_impl->use(true);
    std::string error;

    if (!run) return false;
    // No ref: where the focus already is
    if (!ref.empty()) {
        const std::optional<x::app::Value> focused = this->_impl->script(*run, tab,
            {{"op", "focus"}, {"ref", std::string{ref}}, {"text", std::string{text}}, {"secret", false}});

        if (!focused) return false;
        if (focused->contains("done") && (*focused)["done"] == true) return true; // a choice of a list
        // The content is selected: an empty text erases it
        if (text.empty()) return this->key(tab, "Delete");
    }
    if (run->driver->insert(std::string{tab}, text, error)) return true;
    return this->_impl->fail(error);
}

bool x::eyes::Browser::key(std::string_view tab, std::string_view code)
{
    const std::shared_ptr<x::eyes::BrowserSession> run = this->_impl->use(true);
    const std::optional<x::eyes::KeyChord> chord = x::eyes::parse_chord(code);
    std::string error;

    if (!run) return false;
    if (!chord) return this->_impl->fail("Unknown key: " + std::string{code});
    if (run->driver->press(std::string{tab}, *chord, error)) return true;
    return this->_impl->fail(error);
}

bool x::eyes::Browser::scroll(std::string_view tab, const int dy)
{
    const std::shared_ptr<x::eyes::BrowserSession> run = this->_impl->use(true);
    std::string error;

    if (!run) return false;

    const std::optional<x::app::Value> view = this->_impl->script(*run, tab, {{"op", "state"}});

    if (!view) return false;

    const x::app::Value width = view->value("width", x::app::Value(0));
    const x::app::Value height = view->value("height", x::app::Value(0));

    if (!width.is_number() || !height.is_number()) return this->_impl->fail("The page gave an unexpected answer");
    if (run->driver->wheel(std::string{tab}, width.get<int>() / 2, height.get<int>() / 2, dy, error)) return true;
    return this->_impl->fail(error);
}

bool x::eyes::Browser::wait(std::string_view tab, const x::eyes::WaitFor& what, const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;

    while (true) {
        const std::shared_ptr<x::eyes::BrowserSession> run = this->_impl->use(false);

        if (!run) return false;

        // A page being replaced cannot be asked for a moment: tried again
        const std::optional<x::app::Value> state = this->_impl->script(*run, tab, {{"op", "state"}, {"words", what.words}});

        if (state) {
            const x::app::Value url = state->value("url", x::app::Value(""));
            const bool there = url.is_string() && url.get<std::string>().find(what.url) != std::string::npos;

            if (there && state->value("shows", x::app::Value(false)) == true
                && (!what.loaded || state->value("ready", x::app::Value(false)) == true)) return true;
        }
        if (std::chrono::steady_clock::now() >= end) return this->_impl->fail("What was waited for did not come in time");
        std::this_thread::sleep_for(X_EYES_WAIT);
    }
}

std::optional<x::desktop::Image> x::eyes::Browser::picture(std::string_view tab, std::optional<std::string> ref)
{
    const std::shared_ptr<x::eyes::BrowserSession> run = this->_impl->use(false);
    std::string error;

    if (!run) return std::nullopt;

    // Frozen: the page is not scrolled to the element, its picture cannot be taken
    if (ref && this->_impl->frozen) {
        this->_impl->fail("Stopped by the user.");
        return std::nullopt;
    }

    const std::optional<x::app::Value> secrets = this->_impl->script(*run, tab, {{"op", "secrets"}, {"ref", ref.value_or("")}});

    if (!secrets) return std::nullopt;

    const std::optional<std::string> bytes = run->driver->screenshot(std::string{tab}, error);
    std::optional<x::desktop::Image> image = bytes ? x::desktop::read_png(*bytes) : std::nullopt;

    if (!image || image->empty()) {
        this->_impl->fail(error.empty() ? "The browser gave no picture" : error);
        return std::nullopt;
    }

    // The picture may be larger than the view in pixels of the page
    const x::app::Value width = secrets->value("width", x::app::Value(0));
    const double scale = width.is_number() && width.get<double>() > 0 ? image->width / width.get<double>() : 1.0;
    std::vector<x::desktop::Rect> areas;

    for (const x::app::Value& box: secrets->value("areas", x::app::Value::array())) areas.push_back(rect_of(box, scale));

    x::desktop::Image result = x::desktop::masked(std::move(*image), areas);

    if (ref) result = x::desktop::crop(result, rect_of(secrets->value("target", x::app::Value::array()), scale));
    return result;
}

bool x::eyes::Browser::fillSecret(std::string_view tab, std::string_view ref, const x::app::Secret& secret)
{
    const std::shared_ptr<x::eyes::BrowserSession> run = this->_impl->use(true);
    std::string error;

    if (!run) return false;
    if (ref.empty()) return this->_impl->fail("A secret needs the field it goes to");

    // The field is told secret before it is written: never read afterwards
    const std::optional<x::app::Value> focused = this->_impl->script(*run, tab,
        {{"op", "focus"}, {"ref", std::string{ref}}, {"secret", true}});

    if (!focused) return false;
    // The answer of the browser could quote what it was given: not passed on
    if (run->driver->insert(std::string{tab}, secret.view(), error)) return true;
    return this->_impl->fail("The secret could not be typed");
}

std::string x::eyes::PageText::text(void) const
{
    // Quoted and escaped: nothing of the page can forge a line
    // xstyle: ignore-next 1 CPP-AUTO (a lambda has no type to write)
    const auto quoted = [](const std::string& value) {
        return x::app::Value(value).dump(-1, ' ', false, x::app::Value::error_handler_t::replace);
    };
    std::string result;

    for (const x::desktop::Element& element: this->elements) {
        result.append(static_cast<std::size_t>(std::clamp(element.depth, 0, 30)) * 2, ' ');
        result += element.ref + " " + element.role + " " + quoted(element.name);
        if (element.secret) result += " (secret)";
        else if (!element.value.empty()) result += " = " + quoted(element.value);
        if (element.focused) result += " (focused)";
        if (!element.enabled) result += " (disabled)";
        result += '\n';
    }
    return result;
}
