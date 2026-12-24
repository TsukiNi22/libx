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
##  @file hotkey.cpp

File Description:
##  What the HotKey backends share: the combination and the presses in a row
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/input/hotkey.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <charconv>
#include <array>

//----------------------------------------------------------------//
/* DEFINE */
#define ROW_GAP std::chrono::milliseconds(600)
#define F1_KEY 0x70 // VK_F1
#define F_KEYS 24

//----------------------------------------------------------------//
/* STRUCT */

struct NamedKey {
    const char* name; // lower case, as written
    const char* key;
    const char* label;
    std::uint32_t virtualKey;
    bool types; // writes or edits in an application
};

//----------------------------------------------------------------//
/* TOOLS */

_cold static const NamedKey* named_key(const std::string& name)
{
    static const std::array<NamedKey, 28> keys = {{
        {"backspace", "BackSpace", "Backspace", 0x08, true},
        {"tab", "Tab", "Tab", 0x09, true},
        {"return", "Return", "Enter", 0x0D, true},
        {"enter", "Return", "Enter", 0x0D, true},
        {"pause", "Pause", "Pause", 0x13, false},
        {"escape", "Escape", "Escape", 0x1B, true},
        {"esc", "Escape", "Escape", 0x1B, true},
        {"space", "space", "Space", 0x20, true},
        {"pageup", "Page_Up", "PageUp", 0x21, true},
        {"page_up", "Page_Up", "PageUp", 0x21, true},
        {"pagedown", "Page_Down", "PageDown", 0x22, true},
        {"page_down", "Page_Down", "PageDown", 0x22, true},
        {"end", "End", "End", 0x23, true},
        {"home", "Home", "Home", 0x24, true},
        {"left", "Left", "Left", 0x25, true},
        {"up", "Up", "Up", 0x26, true},
        {"right", "Right", "Right", 0x27, true},
        {"down", "Down", "Down", 0x28, true},
        {"print", "Print", "Print", 0x2C, false},
        {"insert", "Insert", "Insert", 0x2D, true},
        {"delete", "Delete", "Delete", 0x2E, true},
        {"del", "Delete", "Delete", 0x2E, true},
        {"scrolllock", "Scroll_Lock", "ScrollLock", 0x91, false},
        {"scroll_lock", "Scroll_Lock", "ScrollLock", 0x91, false},
        {"equal", "equal", "Equal", 0xBB, true},
        {"comma", "comma", "Comma", 0xBC, true},
        {"minus", "minus", "Minus", 0xBD, true},
        {"period", "period", "Period", 0xBE, true},
    }};
    const auto found = std::find_if(keys.begin(), keys.end(), [&name](const NamedKey& key) {return name == key.name;});

    return found != keys.end() ? &*found : nullptr;
}

// Sets combination.key, false: unknown
_cold static bool read_key(const std::string& name, x::desktop::KeyCombination& combination, bool& types)
{
    if (name.size() == 1 && ((name[0] >= 'a' && name[0] <= 'z') || (name[0] >= '0' && name[0] <= '9'))) {
        const char upper = name[0] >= 'a' ? static_cast<char>(name[0] - 'a' + 'A') : name[0];
        combination.key = name;
        combination.label = std::string(1, upper);
        combination.virtualKey = static_cast<std::uint32_t>(upper);
        types = true;
        return true;
    }
    if (name.size() >= 2 && name[0] == 'f') {
        int number = 0;
        const std::from_chars_result parsed = std::from_chars(name.data() + 1, name.data() + name.size(), number);
        if (parsed.ec == std::errc{} && parsed.ptr == name.data() + name.size() && number >= 1 && number <= F_KEYS) {
            combination.key = "F" + std::to_string(number);
            combination.label = combination.key;
            combination.virtualKey = static_cast<std::uint32_t>(F1_KEY + number - 1);
            types = false;
            return true;
        }
    }
    const NamedKey* named = named_key(name);
    if (named == nullptr) return false;
    combination.key = named->key;
    combination.label = named->label;
    combination.virtualKey = named->virtualKey;
    types = named->types;
    return true;
}

//----------------------------------------------------------------//
/* FUNCTION */

int x::desktop::PressCounter::press(const std::chrono::steady_clock::time_point at)
{
    this->_count = this->_count > 0 && at - this->_last < ROW_GAP ? this->_count + 1 : 1;
    this->_last = at;
    return this->_count;
}

x::desktop::ThreadedHotKey::~ThreadedHotKey()
{
    (void)this->_thread.request_stop();
    // Destroyed by the function the thread calls: it ends on its own
    if (this->_thread.get_id() == std::this_thread::get_id()) this->_thread.detach();
}

std::optional<x::desktop::KeyCombination> x::desktop::parse_combination(std::string_view text, std::string& error)
{
    x::desktop::KeyCombination combination;
    bool types = false;

    error = "not a key combination: " + std::string(text);
    while (true) {
        const std::size_t cut = text.find('+');
        const std::string part = x::app::lower(x::app::trim(text.substr(0, cut)));
        const bool last = cut == std::string_view::npos;

        if (part.empty()) return std::nullopt;
        if (last) {
            if (!read_key(part, combination, types)) return std::nullopt;
            break;
        }
        if (part == "ctrl" || part == "control") combination.ctrl = true;
        else if (part == "alt") combination.alt = true;
        else if (part == "shift") combination.shift = true;
        else if (part == "super" || part == "meta" || part == "win" || part == "logo") combination.super = true;
        else return std::nullopt;
        text.remove_prefix(cut + 1);
    }
    if (types && !combination.ctrl && !combination.alt && !combination.super) {
        error = "this key would be taken from every application: add Ctrl, Alt or Super";
        return std::nullopt;
    }
    error.clear();
    return combination;
}

std::string x::desktop::combination_text(const x::desktop::KeyCombination& combination)
{
    std::string text;

    if (combination.ctrl) text += "Ctrl+";
    if (combination.alt) text += "Alt+";
    if (combination.shift) text += "Shift+";
    if (combination.super) text += "Super+";
    return text + combination.label;
}

std::string x::desktop::portal_trigger(const x::desktop::KeyCombination& combination)
{
    std::string trigger;

    if (combination.ctrl) trigger += "CTRL+";
    if (combination.alt) trigger += "ALT+";
    if (combination.shift) trigger += "SHIFT+";
    if (combination.super) trigger += "LOGO+";
    return trigger + combination.key;
}
