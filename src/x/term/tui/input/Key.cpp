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
##  @file Key.cpp

File Description:
##  Names of the keys and their parsing
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/tui/input/Key.hpp"
#include "x/term/text/unicode.hpp"
#include <algorithm>
#include <charconv>
#include <utility>
#include <array>

static constexpr std::array<std::pair<x::term::KeyCode, std::string_view>, 14> NAMES = {{
    {x::term::KeyCode::Enter, "enter"},
    {x::term::KeyCode::Escape, "escape"},
    {x::term::KeyCode::Tab, "tab"},
    {x::term::KeyCode::Backspace, "backspace"},
    {x::term::KeyCode::Insert, "insert"},
    {x::term::KeyCode::Delete, "delete"},
    {x::term::KeyCode::Up, "up"},
    {x::term::KeyCode::Down, "down"},
    {x::term::KeyCode::Left, "left"},
    {x::term::KeyCode::Right, "right"},
    {x::term::KeyCode::Home, "home"},
    {x::term::KeyCode::End, "end"},
    {x::term::KeyCode::PageUp, "pageup"},
    {x::term::KeyCode::PageDown, "pagedown"},
}};

std::string x::term::key_name(const x::term::Key& key)
{
    std::string name;

    if (key.code == x::term::KeyCode::None) return name;
    if (key.ctrl) name += "ctrl+";
    if (key.alt) name += "alt+";
    if (key.shift) name += "shift+";
    if (key.code == x::term::KeyCode::Char) {
        if (key.ch == U' ') name += "space";
        else x::term::encode_utf8(key.ch, name);
        return name;
    }
    if (key.code == x::term::KeyCode::Function) return name + "f" + std::to_string(key.function);
    for (const auto &[code, text]: NAMES) {
        if (code == key.code) name += text;
    }
    return name;
}

std::optional<x::term::Key> x::term::parse_key(std::string_view name)
{
    x::term::Key key;

    // Modifiers first: what stays is the key, "ctrl++" included
    while (true) {
        bool* modifier = nullptr;

        if (name.starts_with("ctrl+")) modifier = &key.ctrl;
        else if (name.starts_with("alt+")) modifier = &key.alt;
        else if (name.starts_with("shift+")) modifier = &key.shift;
        if (modifier == nullptr) break; // no modifier left
        *modifier = true;
        name.remove_prefix(name.find('+') + 1);
    }
    if (name.empty()) return std::nullopt;

    for (const auto &[code, text]: NAMES) {
        if (text != name) continue;
        key.code = code;
        return key;
    }
    if (name.size() > 1 && name.front() == 'f') {
        int number = 0;
        const std::from_chars_result result = std::from_chars(name.data() + 1, name.data() + name.size(), number);

        if (result.ec != std::errc() || result.ptr != name.data() + name.size() || number < 1 || number > 12) return std::nullopt;
        key.code = x::term::KeyCode::Function;
        key.function = static_cast<std::uint8_t>(number);
        return key;
    }

    key.code = x::term::KeyCode::Char;
    if (name == "space") {
        key.ch = U' ';
        return key;
    }
    std::size_t pos = 0;
    key.ch = x::term::decode_utf8(name, pos);
    if (pos != name.size()) return std::nullopt;
    return key;
}

bool x::term::is_key(const x::term::Event& event, std::string_view name)
{
    const x::term::Key* key = std::get_if<x::term::Key>(&event);
    const std::optional<x::term::Key> wanted = x::term::parse_key(name);

    return key != nullptr && wanted && *key == *wanted;
}
