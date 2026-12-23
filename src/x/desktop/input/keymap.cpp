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
##  @file keymap.cpp

File Description:
##  One table of the keys: KeyboardEvent.code, Linux, Windows and macOS codes
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/input/keymap.hpp"
#include <unordered_map>

//----------------------------------------------------------------//
/* STRUCT */

struct KeyEntry {
    std::string_view code; // KeyboardEvent.code
    int evdev; // KEY_*
    std::uint16_t scancode; // set 1, 0xE0xx = extended
    std::uint16_t virtualKey; // VK_* fallback
    int mac; // kVK_*, -1 = none
};

//----------------------------------------------------------------//
/* TABLE */

// Main block: the set 1 scancodes are the evdev codes (1 - 88)
static constexpr KeyEntry KEYS[] = {
    /* letters */
    {"KeyA", 30, 0x1E, 0, 0x00}, {"KeyB", 48, 0x30, 0, 0x0B}, {"KeyC", 46, 0x2E, 0, 0x08}, {"KeyD", 32, 0x20, 0, 0x02},
    {"KeyE", 18, 0x12, 0, 0x0E}, {"KeyF", 33, 0x21, 0, 0x03}, {"KeyG", 34, 0x22, 0, 0x05}, {"KeyH", 35, 0x23, 0, 0x04},
    {"KeyI", 23, 0x17, 0, 0x22}, {"KeyJ", 36, 0x24, 0, 0x26}, {"KeyK", 37, 0x25, 0, 0x28}, {"KeyL", 38, 0x26, 0, 0x25},
    {"KeyM", 50, 0x32, 0, 0x2E}, {"KeyN", 49, 0x31, 0, 0x2D}, {"KeyO", 24, 0x18, 0, 0x1F}, {"KeyP", 25, 0x19, 0, 0x23},
    {"KeyQ", 16, 0x10, 0, 0x0C}, {"KeyR", 19, 0x13, 0, 0x0F}, {"KeyS", 31, 0x1F, 0, 0x01}, {"KeyT", 20, 0x14, 0, 0x11},
    {"KeyU", 22, 0x16, 0, 0x20}, {"KeyV", 47, 0x2F, 0, 0x09}, {"KeyW", 17, 0x11, 0, 0x0D}, {"KeyX", 45, 0x2D, 0, 0x07},
    {"KeyY", 21, 0x15, 0, 0x10}, {"KeyZ", 44, 0x2C, 0, 0x06},

    /* digits */
    {"Digit1", 2, 0x02, 0, 0x12}, {"Digit2", 3, 0x03, 0, 0x13}, {"Digit3", 4, 0x04, 0, 0x14}, {"Digit4", 5, 0x05, 0, 0x15},
    {"Digit5", 6, 0x06, 0, 0x17}, {"Digit6", 7, 0x07, 0, 0x16}, {"Digit7", 8, 0x08, 0, 0x1A}, {"Digit8", 9, 0x09, 0, 0x1C},
    {"Digit9", 10, 0x0A, 0, 0x19}, {"Digit0", 11, 0x0B, 0, 0x1D},

    /* punctuation */
    {"Minus", 12, 0x0C, 0, 0x1B}, {"Equal", 13, 0x0D, 0, 0x18}, {"BracketLeft", 26, 0x1A, 0, 0x21}, {"BracketRight", 27, 0x1B, 0, 0x1E},
    {"Semicolon", 39, 0x27, 0, 0x29}, {"Quote", 40, 0x28, 0, 0x27}, {"Backquote", 41, 0x29, 0, 0x32}, {"Backslash", 43, 0x2B, 0, 0x2A},
    {"Comma", 51, 0x33, 0, 0x2B}, {"Period", 52, 0x34, 0, 0x2F}, {"Slash", 53, 0x35, 0, 0x2C}, {"IntlBackslash", 86, 0x56, 0, 0x0A},
    {"IntlRo", 89, 0x73, 0, 0x5E}, {"IntlYen", 124, 0x7D, 0, 0x5D},

    /* editing */
    {"Escape", 1, 0x01, 0, 0x35}, {"Backspace", 14, 0x0E, 0, 0x33}, {"Tab", 15, 0x0F, 0, 0x30}, {"Enter", 28, 0x1C, 0, 0x24},
    {"Space", 57, 0x39, 0, 0x31}, {"CapsLock", 58, 0x3A, 0, 0x39}, {"Insert", 110, 0xE052, 0, 0x72}, {"Delete", 111, 0xE053, 0, 0x75},
    {"Home", 102, 0xE047, 0, 0x73}, {"End", 107, 0xE04F, 0, 0x77}, {"PageUp", 104, 0xE049, 0, 0x74}, {"PageDown", 109, 0xE051, 0, 0x79},
    {"ArrowUp", 103, 0xE048, 0, 0x7E}, {"ArrowDown", 108, 0xE050, 0, 0x7D}, {"ArrowLeft", 105, 0xE04B, 0, 0x7B}, {"ArrowRight", 106, 0xE04D, 0, 0x7C},
    {"PrintScreen", 99, 0xE037, 0, -1}, {"ScrollLock", 70, 0x46, 0, -1}, {"Pause", 119, 0, 0x13, -1}, {"ContextMenu", 127, 0xE05D, 0, 0x6E},

    /* modifiers */
    {"ShiftLeft", 42, 0x2A, 0, 0x38}, {"ShiftRight", 54, 0x36, 0, 0x3C}, {"ControlLeft", 29, 0x1D, 0, 0x3B}, {"ControlRight", 97, 0xE01D, 0, 0x3E},
    {"AltLeft", 56, 0x38, 0, 0x3A}, {"AltRight", 100, 0xE038, 0, 0x3D}, {"MetaLeft", 125, 0xE05B, 0, 0x37}, {"MetaRight", 126, 0xE05C, 0, 0x36},
    {"OSLeft", 125, 0xE05B, 0, 0x37}, {"OSRight", 126, 0xE05C, 0, 0x36},

    /* function */
    {"F1", 59, 0x3B, 0, 0x7A}, {"F2", 60, 0x3C, 0, 0x78}, {"F3", 61, 0x3D, 0, 0x63}, {"F4", 62, 0x3E, 0, 0x76},
    {"F5", 63, 0x3F, 0, 0x60}, {"F6", 64, 0x40, 0, 0x61}, {"F7", 65, 0x41, 0, 0x62}, {"F8", 66, 0x42, 0, 0x64},
    {"F9", 67, 0x43, 0, 0x65}, {"F10", 68, 0x44, 0, 0x6D}, {"F11", 87, 0x57, 0, 0x67}, {"F12", 88, 0x58, 0, 0x6F},
    {"F13", 183, 0x64, 0, 0x69}, {"F14", 184, 0x65, 0, 0x6B}, {"F15", 185, 0x66, 0, 0x71}, {"F16", 186, 0x67, 0, 0x6A},
    {"F17", 187, 0x68, 0, 0x40}, {"F18", 188, 0x69, 0, 0x4F}, {"F19", 189, 0x6A, 0, 0x50}, {"F20", 190, 0x6B, 0, 0x5A},
    {"F21", 191, 0x6C, 0, -1}, {"F22", 192, 0x6D, 0, -1}, {"F23", 193, 0x6E, 0, -1}, {"F24", 194, 0x76, 0, -1},

    /* numpad */
    {"NumLock", 69, 0x45, 0, 0x47}, {"NumpadDivide", 98, 0xE035, 0, 0x4B}, {"NumpadMultiply", 55, 0x37, 0, 0x43}, {"NumpadSubtract", 74, 0x4A, 0, 0x4E},
    {"NumpadAdd", 78, 0x4E, 0, 0x45}, {"NumpadEnter", 96, 0xE01C, 0, 0x4C}, {"NumpadDecimal", 83, 0x53, 0, 0x41}, {"NumpadEqual", 117, 0x59, 0, 0x51},
    {"Numpad0", 82, 0x52, 0, 0x52}, {"Numpad1", 79, 0x4F, 0, 0x53}, {"Numpad2", 80, 0x50, 0, 0x54}, {"Numpad3", 81, 0x51, 0, 0x55},
    {"Numpad4", 75, 0x4B, 0, 0x56}, {"Numpad5", 76, 0x4C, 0, 0x57}, {"Numpad6", 77, 0x4D, 0, 0x58}, {"Numpad7", 71, 0x47, 0, 0x59},
    {"Numpad8", 72, 0x48, 0, 0x5B}, {"Numpad9", 73, 0x49, 0, 0x5C}, {"NumpadComma", 121, 0x7E, 0, 0x5F}, {"NumpadParenLeft", 179, 0, 0, -1},
    {"NumpadParenRight", 180, 0, 0, -1},

    /* media */
    {"AudioVolumeMute", 113, 0xE020, 0, 0x4A}, {"AudioVolumeDown", 114, 0xE02E, 0, 0x49}, {"AudioVolumeUp", 115, 0xE030, 0, 0x48},
    {"MediaPlayPause", 164, 0xE022, 0, -1}, {"MediaStop", 166, 0xE024, 0, -1}, {"MediaTrackNext", 163, 0xE019, 0, -1},
    {"MediaTrackPrevious", 165, 0xE010, 0, -1}, {"MediaPlay", 200, 0, 0, -1}, {"MediaPause", 201, 0, 0, -1}, {"MediaFastForward", 208, 0, 0, -1},
    {"MediaRewind", 168, 0, 0, -1}, {"MediaRecord", 167, 0, 0, -1}, {"Eject", 161, 0, 0, -1}, {"MediaSelect", 171, 0xE06D, 0, -1},

    /* browser, apps and system (the scancodes of Windows: E0 6A...) */
    {"BrowserBack", 158, 0xE06A, 0, -1}, {"BrowserForward", 159, 0xE069, 0, -1}, {"BrowserRefresh", 173, 0xE067, 0, -1}, {"BrowserStop", 128, 0xE068, 0, -1},
    {"BrowserSearch", 217, 0xE065, 0, -1}, {"BrowserFavorites", 156, 0xE066, 0, -1}, {"BrowserHome", 172, 0xE032, 0, -1}, {"LaunchMail", 155, 0xE06C, 0, -1},
    {"LaunchApp1", 157, 0xE06B, 0, -1}, {"LaunchApp2", 140, 0xE021, 0, -1}, {"Power", 116, 0xE05E, 0, -1}, {"Sleep", 142, 0xE05F, 0, -1},
    {"WakeUp", 143, 0xE063, 0, -1}, {"BrightnessDown", 224, 0, 0, -1}, {"BrightnessUp", 225, 0, 0, -1},

    /* edit keys of some keyboards (Sun, laptops) */
    {"Help", 138, 0, 0x2F, -1}, {"Undo", 131, 0, 0, -1}, {"Again", 129, 0, 0, -1}, {"Copy", 133, 0, 0, -1},
    {"Paste", 135, 0, 0, -1}, {"Cut", 137, 0, 0, -1}, {"Find", 136, 0, 0, -1}, {"Props", 130, 0, 0, -1},
    {"Open", 134, 0, 0, -1},

    /* languages (Japanese, Korean) */
    {"Convert", 92, 0x79, 0, -1}, {"NonConvert", 94, 0x7B, 0, -1}, {"KanaMode", 93, 0x70, 0, -1}, {"Lang1", 122, 0, 0x15, 0x68},
    {"Lang2", 123, 0, 0x19, 0x66}, {"Lang3", 90, 0x78, 0, -1}, {"Lang4", 91, 0x77, 0, -1},
};

// US layout: the characters of the main block and the key of each, unshifted then shifted
static constexpr std::string_view TEXT_PLAIN = "abcdefghijklmnopqrstuvwxyz1234567890-=[];'`\\,./ \n\r\t";
static constexpr std::string_view TEXT_SHIFT = "ABCDEFGHIJKLMNOPQRSTUVWXYZ!@#$%^&*()_+{}:\"~|<>?";
static constexpr std::string_view TEXT_CODES[] = {
    "KeyA", "KeyB", "KeyC", "KeyD", "KeyE", "KeyF", "KeyG", "KeyH", "KeyI", "KeyJ", "KeyK", "KeyL", "KeyM",
    "KeyN", "KeyO", "KeyP", "KeyQ", "KeyR", "KeyS", "KeyT", "KeyU", "KeyV", "KeyW", "KeyX", "KeyY", "KeyZ",
    "Digit1", "Digit2", "Digit3", "Digit4", "Digit5", "Digit6", "Digit7", "Digit8", "Digit9", "Digit0",
    "Minus", "Equal", "BracketLeft", "BracketRight", "Semicolon", "Quote", "Backquote", "Backslash",
    "Comma", "Period", "Slash", "Space", "Enter", "Enter", "Tab",
};

//----------------------------------------------------------------//
/* FUNCTION */

std::optional<x::desktop::KeyInfo> x::desktop::key_info(std::string_view code)
{
    static const std::unordered_map<std::string_view, const KeyEntry*> keys = [](void) {
        std::unordered_map<std::string_view, const KeyEntry*> map;
        for (const KeyEntry& entry: KEYS)
            map.emplace(entry.code, &entry);
        return map;
    }();
    auto it = keys.find(code);

    if (it == keys.end()) return std::nullopt;

    const KeyEntry& entry = *it->second;
    return x::desktop::KeyInfo{entry.evdev, static_cast<std::uint16_t>(entry.scancode & 0xFF), (entry.scancode & 0xFF00) == 0xE000, entry.virtualKey, entry.mac};
}

std::optional<x::desktop::TextKey> x::desktop::text_key(const char32_t character)
{
    std::size_t index = 0;

    if (character == 0 || character > 0x7F) return std::nullopt;
    index = TEXT_PLAIN.find(static_cast<char>(character));
    if (index != std::string_view::npos) return x::desktop::TextKey{TEXT_CODES[index], false};
    index = TEXT_SHIFT.find(static_cast<char>(character));
    if (index != std::string_view::npos) return x::desktop::TextKey{TEXT_CODES[index], true}; // same order as the unshifted ones
    return std::nullopt;
}

std::string_view x::desktop::code_from_evdev(const int evdev)
{
    for (const KeyEntry& entry: KEYS)
        if (entry.evdev == evdev) return entry.code;
    return "";
}

std::string_view x::desktop::code_from_scancode(const std::uint16_t scancode, const bool extended)
{
    const std::uint16_t wanted = static_cast<std::uint16_t>((extended ? 0xE000 : 0) | (scancode & 0xFF));

    if (scancode == 0) return "";
    for (const KeyEntry& entry: KEYS)
        if (entry.scancode == wanted) return entry.code;
    return "";
}

std::string_view x::desktop::code_from_mac(const int keycode)
{
    if (keycode < 0) return "";
    for (const KeyEntry& entry: KEYS)
        if (entry.mac == keycode) return entry.code;
    return "";
}
