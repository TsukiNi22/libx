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
##  @file Layout.cpp

File Description:
##  Definition of the Layout's methods
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/input/keymap.hpp"
#include "x/desktop/input/Layout.hpp"
#include "x/app/text.hpp"

//----------------------------------------------------------------//
/* TOOLS */

_hot static std::uint32_t slot_of(const int evdev, const bool shift, const bool altgr)
{
    return static_cast<std::uint32_t>(evdev) << 2 | (shift ? 1u : 0u) | (altgr ? 2u : 0u);
}

_cold static int cost_of(const x::desktop::LayoutKey& key)
{
    return (key.shift ? 1 : 0) + (key.altgr ? 2 : 0);
}

// ASCII and Latin-1 only: the letters printed on the keys a layout types with shift
_hot static char32_t lower_of(const char32_t character)
{
    const bool upper = (character >= U'A' && character <= U'Z') || (character >= 0xC0 && character <= 0xDE && character != 0xD7);

    return upper ? character + 0x20 : character;
}

//----------------------------------------------------------------//
/* FUNCTION */

void x::desktop::Layout::add(const char32_t character, const x::desktop::LayoutKey& key)
{
    this->_characters.try_emplace(slot_of(key.evdev, key.shift, key.altgr), character);

    auto [it, inserted] = this->_keys.try_emplace(character, key);
    if (!inserted && cost_of(key) < cost_of(it->second)) it->second = key;
}

void x::desktop::Layout::addDead(const std::uint32_t keysym, const x::desktop::LayoutKey& key)
{
    this->_dead.try_emplace(keysym, key);
}

std::optional<x::desktop::LayoutKey> x::desktop::Layout::find(const char32_t character) const
{
    auto it = this->_keys.find(character);

    if (it == this->_keys.end()) return std::nullopt;
    return it->second;
}

std::optional<x::desktop::LayoutKey> x::desktop::Layout::dead(const std::uint32_t keysym) const
{
    auto it = this->_dead.find(keysym);

    if (it == this->_dead.end()) return std::nullopt;
    return it->second;
}

std::optional<char32_t> x::desktop::Layout::character(const int evdev, const bool shift, const bool altgr) const
{
    auto it = this->_characters.find(slot_of(evdev, shift, altgr));

    if (it == this->_characters.end()) return std::nullopt;
    return it->second;
}

std::string x::desktop::Layout::textOf(std::string_view code, const bool shift, const bool altgr) const
{
    const std::optional<x::desktop::KeyInfo> key = x::desktop::key_info(code);
    std::string text;

    if (!key) return text;
    if (const std::optional<char32_t> found = this->character(key->evdev, shift, altgr))
        x::app::encode_utf8(*found, text);
    return text;
}

std::string_view x::desktop::Layout::codeOf(std::string_view character) const
{
    const std::u32string decoded = x::app::to_utf32(character);

    if (decoded.size() != 1) return "";

    const std::optional<x::desktop::LayoutKey> key = this->find(lower_of(decoded.front()));
    return key ? x::desktop::code_from_evdev(key->evdev) : std::string_view();
}

void x::desktop::Layout::clear(void)
{
    this->_keys.clear();
    this->_dead.clear();
    this->_characters.clear();
    this->_name.clear();
}
