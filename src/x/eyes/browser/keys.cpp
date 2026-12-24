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
##  @file keys.cpp

File Description:
##  Table of the keys and reading of a chord
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>

#include "x/eyes/browser/keys.hpp"

//----------------------------------------------------------------//
/* STRUCT */
struct Entry {
    std::string_view code;
    std::string_view key;
    std::string_view shifted;
    std::string_view webdriver; // "": the character itself
    int virtualKey;
};

struct Modifier {
    std::string_view code;
    std::string_view key;
    std::string_view webdriver;
    int virtualKey;
    int mask;
};

//----------------------------------------------------------------//
/* DATA */
static constexpr Entry ENTRIES[] = {
    {"Enter", "Enter", "Enter", "\uE007", 13},
    {"NumpadEnter", "Enter", "Enter", "\uE007", 13},
    {"Tab", "Tab", "Tab", "\uE004", 9},
    {"Escape", "Escape", "Escape", "\uE00C", 27},
    {"Backspace", "Backspace", "Backspace", "\uE003", 8},
    {"Delete", "Delete", "Delete", "\uE017", 46},
    {"Insert", "Insert", "Insert", "\uE016", 45},
    {"Space", " ", " ", "", 32},
    {"PageUp", "PageUp", "PageUp", "\uE00E", 33},
    {"PageDown", "PageDown", "PageDown", "\uE00F", 34},
    {"End", "End", "End", "\uE010", 35},
    {"Home", "Home", "Home", "\uE011", 36},
    {"ArrowLeft", "ArrowLeft", "ArrowLeft", "\uE012", 37},
    {"ArrowUp", "ArrowUp", "ArrowUp", "\uE013", 38},
    {"ArrowRight", "ArrowRight", "ArrowRight", "\uE014", 39},
    {"ArrowDown", "ArrowDown", "ArrowDown", "\uE015", 40},
    {"Minus", "-", "_", "", 189},
    {"Equal", "=", "+", "", 187},
    {"BracketLeft", "[", "{", "", 219},
    {"BracketRight", "]", "}", "", 221},
    {"Backslash", "\\", "|", "", 220},
    {"Semicolon", ";", ":", "", 186},
    {"Quote", "'", "\"", "", 222},
    {"Backquote", "`", "~", "", 192},
    {"Comma", ",", "<", "", 188},
    {"Period", ".", ">", "", 190},
    {"Slash", "/", "?", "", 191},
};

static constexpr Modifier MODIFIERS[] = {
    {"Control", "Control", "\uE009", 17, 2},
    {"Shift", "Shift", "\uE008", 16, 8},
    {"Alt", "Alt", "\uE00A", 18, 1},
    {"Meta", "Meta", "\uE03D", 91, 4},
};

static constexpr std::string_view SHIFTED_DIGITS = ")!@#$%^&*(";

_nodiscard static const Modifier* modifier_of(std::string_view code)
{
    for (const Modifier& modifier: MODIFIERS) {
        const std::string name{modifier.code};

        if (code == name || code == name + "Left" || code == name + "Right") return &modifier;
    }
    return nullptr;
}

_nodiscard static std::optional<x::eyes::Key> key_of(std::string_view code, const bool shift)
{
    x::eyes::Key result{std::string{code}, "", "", "", 0};

    if (code.size() == 4 && code.starts_with("Key") && code[3] >= 'A' && code[3] <= 'Z') {
        result.key = std::string(1, shift ? code[3] : static_cast<char>(code[3] - 'A' + 'a'));
        result.virtualKey = code[3];
    } else if (code.size() == 6 && code.starts_with("Digit") && code[5] >= '0' && code[5] <= '9') {
        result.key = std::string(1, shift ? SHIFTED_DIGITS[static_cast<std::size_t>(code[5] - '0')] : code[5]);
        result.virtualKey = code[5];
    } else if (code.size() >= 2 && code.size() <= 3 && code[0] == 'F' && code.substr(1).find_first_not_of("0123456789") == std::string_view::npos) {
        const int number = std::stoi(std::string{code.substr(1)});

        if (number < 1 || number > 12) return std::nullopt;
        result.key = std::string{code};
        result.webdriver = std::string{"\xEE\x80"} + static_cast<char>(0xB1 + number - 1); // U+E031 is F1
        result.virtualKey = 111 + number;
        return result;
    } else {
        for (const Entry& entry: ENTRIES) {
            if (entry.code != code) continue;
            result.key = shift ? entry.shifted : entry.key;
            result.webdriver = entry.webdriver;
            result.virtualKey = entry.virtualKey;
            break;
        }
        if (result.key.empty()) return std::nullopt;
    }

    // A name of more than one character writes nothing, but Enter
    if (result.key.size() == 1) result.text = result.key;
    if (result.key == "Enter") result.text = "\r";
    if (result.webdriver.empty()) result.webdriver = result.key;
    return result;
}

std::optional<x::eyes::KeyChord> x::eyes::parse_chord(std::string_view chord)
{
    x::eyes::KeyChord result;
    std::size_t start = 0;
    bool shift = false;

    for (std::size_t plus = chord.find('+'); plus != std::string_view::npos; plus = chord.find('+', start)) {
        const Modifier* modifier = modifier_of(chord.substr(start, plus - start));

        if (modifier == nullptr) return std::nullopt;
        result.modifiers.push_back({std::string{chord.substr(start, plus - start)}, std::string{modifier->key},
            std::string{modifier->webdriver}, "", modifier->virtualKey});
        result.mask |= modifier->mask;
        shift = shift || modifier->key == "Shift";
        start = plus + 1;
    }

    const std::string_view last = chord.substr(start);

    if (const Modifier* modifier = modifier_of(last)) {
        result.key = {std::string{last}, std::string{modifier->key}, std::string{modifier->webdriver}, "", modifier->virtualKey};
        return result;
    }

    const std::optional<x::eyes::Key> key = key_of(last, shift);

    if (!key) return std::nullopt;
    result.key = *key;
    if ((result.mask & 7) != 0) result.key.text.clear(); // a shortcut writes nothing
    return result;
}
