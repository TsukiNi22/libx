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
##  @file wayland.cpp

File Description:
##  The bytes of the Wayland protocol and the keymaps of a virtual keyboard
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/hidden/wayland.hpp"
#include <algorithm>
#include <cstring>
#include <format>

//----------------------------------------------------------------//
/* DEFINE */
#define HEADER_BYTES 8
#define MAX_KEYS 240 // the codes of a keymap, past the 8 xkb reserves
#define FIRST_CODE 9 // xkb keycode of the evdev code 1

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::WaylandMessage& x::desktop::WaylandMessage::add(const std::uint32_t value)
{
    this->_words.push_back(value);
    return *this;
}

// Its length with the ending 0, then the bytes padded to 4
x::desktop::WaylandMessage& x::desktop::WaylandMessage::add(std::string_view text)
{
    const std::size_t size = text.size() + 1;
    std::vector<std::uint32_t> padded((size + 3) / 4, 0);

    if (!text.empty()) std::memcpy(padded.data(), text.data(), text.size());
    this->_words.push_back(static_cast<std::uint32_t>(size));
    this->_words.insert(this->_words.end(), padded.begin(), padded.end());
    return *this;
}

std::vector<std::uint32_t> x::desktop::WaylandMessage::words(void) const
{
    std::vector<std::uint32_t> words = this->_words;

    words[1] = (static_cast<std::uint32_t>(words.size() * sizeof(std::uint32_t)) << 16) | (words[1] & 0xFFFF);
    return words;
}

std::optional<x::desktop::WaylandEvent> x::desktop::take_event(std::vector<std::uint8_t>& received)
{
    std::uint32_t header[2] = {};

    if (received.size() < HEADER_BYTES) return std::nullopt;
    std::memcpy(header, received.data(), HEADER_BYTES);

    const std::size_t size = header[1] >> 16;
    if (size < HEADER_BYTES || size % 4 != 0 || received.size() < size) return std::nullopt;

    x::desktop::WaylandEvent event = {header[0], static_cast<std::uint16_t>(header[1] & 0xFFFF), {}};
    event.words.resize((size - HEADER_BYTES) / 4);
    if (!event.words.empty()) std::memcpy(event.words.data(), received.data() + HEADER_BYTES, size - HEADER_BYTES);
    received.erase(received.begin(), received.begin() + static_cast<std::ptrdiff_t>(size));
    return event;
}

std::string x::desktop::wayland_string(const std::vector<std::uint32_t>& words, std::size_t& at)
{
    if (at >= words.size()) return "";

    const std::size_t size = words[at];
    const std::size_t count = size / 4 + (size % 4 != 0 ? 1 : 0);
    at++;
    if (size == 0 || count > words.size() - at) {
        at = words.size();
        return "";
    }

    std::string text(size - 1, '\0');
    if (!text.empty()) std::memcpy(text.data(), words.data() + at, text.size());
    at += count;
    return text;
}

std::string x::desktop::base_keymap(void)
{
    return "xkb_keymap {\n"
        "xkb_keycodes { include \"evdev+aliases(qwerty)\" };\n"
        "xkb_types { include \"complete\" };\n"
        "xkb_compat { include \"complete\" };\n"
        "xkb_symbols { include \"pc+us+inet(evdev)\" };\n"
        "};\n";
}

std::string x::desktop::character_keymap(const std::u32string& characters)
{
    const std::size_t count = std::min<std::size_t>(characters.size(), MAX_KEYS);
    std::string codes;
    std::string symbols;

    for (std::size_t i = 0; i < count; i++) {
        const char32_t character = characters[i];
        std::string symbol = std::format("U{:04X}", static_cast<std::uint32_t>(character));
        if (character == U'\n' || character == U'\r') symbol = "Return";
        else if (character == U'\t') symbol = "Tab";
        codes += std::format("<K{}> = {};\n", i, FIRST_CODE + i);
        symbols += std::format("key <K{}> {{[{}]}};\n", i, symbol);
    }
    return "xkb_keymap {\nxkb_keycodes \"x\" {\nminimum = 8;\nmaximum = 255;\n" + codes + "};\n"
        "xkb_types \"x\" { include \"complete\" };\n"
        "xkb_compat \"x\" { include \"complete\" };\n"
        "xkb_symbols \"x\" {\n" + symbols + "};\n};\n";
}
