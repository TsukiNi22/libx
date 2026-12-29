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
##  @file plan.cpp

File Description:
##  Text turned into key taps of a layout
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/input/keymap.hpp"
#include "x/desktop/input/plan.hpp"
#include "x/app/text.hpp"
#include <string>
#include <format>

//----------------------------------------------------------------//
/* DEFINE */

/* evdev codes */
#define EV_TAB 15
#define EV_ENTER 28
#define EV_LEFTCTRL 29
#define EV_U 22
#define EV_LEFTSHIFT 42
#define EV_SPACE 57
#define EV_RIGHTALT 100

//----------------------------------------------------------------//
/* STRUCT */

// Characters made by a dead key of xkb then a base letter: composed[i] = dead + bases[i]
struct DeadKey {
    std::uint32_t keysym; // XK_dead_*
    std::u32string_view bases;
    std::u32string_view composed;
};

//----------------------------------------------------------------//
/* TABLE */

static constexpr DeadKey DEAD_KEYS[] = {
    {0xfe50, U"AEIOUaeiou", U"ÀÈÌÒÙàèìòù"}, // grave
    {0xfe51, U"ACEILNORSUYZacegilnorsuyz", U"ÁĆÉÍĹŃÓŔŚÚÝŹáćéǵíĺńóŕśúýź"}, // acute
    {0xfe52, U"ACEGHIJOSUWYaceghijosuwy", U"ÂĈÊĜĤÎĴÔŜÛŴŶâĉêĝĥîĵôŝûŵŷ"}, // circumflex
    {0xfe53, U"AINOUainou", U"ÃĨÑÕŨãĩñõũ"}, // tilde
    {0xfe57, U"AEIOUYaeiouy", U"ÄËÏÖÜŸäëïöüÿ"}, // diaeresis
    {0xfe58, U"AUau", U"ÅŮåů"}, // ring
    {0xfe5b, U"CSTcst", U"ÇŞŢçşţ"}, // cedilla
};

//----------------------------------------------------------------//
/* TOOLS */

// A key pressed then released, with its shift / altgr held around it
_hot static x::desktop::KeyTap press(const x::desktop::LayoutKey& key)
{
    x::desktop::KeyTap tap;

    tap.reserve(6);
    if (key.shift) tap.push_back({EV_LEFTSHIFT, true});
    if (key.altgr) tap.push_back({EV_RIGHTALT, true});
    tap.push_back({key.evdev, true});
    tap.push_back({key.evdev, false});
    if (key.altgr) tap.push_back({EV_RIGHTALT, false});
    if (key.shift) tap.push_back({EV_LEFTSHIFT, false});
    return tap;
}

_hot static bool press_dead(std::vector<x::desktop::KeyTap>& taps, const x::desktop::Layout& layout, const char32_t character)
{
    for (const DeadKey& dead: DEAD_KEYS) {
        const std::size_t index = dead.composed.find(character);
        if (index == std::u32string_view::npos) continue;
        const std::optional<x::desktop::LayoutKey> accent = layout.dead(dead.keysym);
        const std::optional<x::desktop::LayoutKey> base = layout.find(dead.bases[index]);
        if (!accent || !base) return false;
        taps.push_back(press(*accent));
        taps.push_back(press(*base));
        return true;
    }
    return false;
}

// No key types it: the unicode input of gtk / ibus (ctrl + shift + u, the hex code, space)
_cold static bool press_code(std::vector<x::desktop::KeyTap>& taps, const x::desktop::Layout& layout, const char32_t character)
{
    const std::string hex = std::format("{:x}", static_cast<std::uint32_t>(character));

    for (const char digit: hex)
        if (!layout.find(static_cast<char32_t>(digit))) return false;
    taps.push_back({{EV_LEFTCTRL, true}, {EV_LEFTSHIFT, true}, {EV_U, true}, {EV_U, false}, {EV_LEFTSHIFT, false}, {EV_LEFTCTRL, false}});
    for (const char digit: hex)
        taps.push_back(press(*layout.find(static_cast<char32_t>(digit))));
    taps.push_back(press({EV_SPACE, false, false}));
    return true;
}

//----------------------------------------------------------------//
/* FUNCTION */

std::vector<x::desktop::KeyTap> x::desktop::plan_text(const x::desktop::Layout& layout, std::string_view text, std::size_t* dropped)
{
    const std::u32string characters = x::app::to_utf32(text);
    std::vector<x::desktop::KeyTap> taps;

    taps.reserve(characters.size());
    std::size_t lost = 0;
    for (std::size_t i = 0; i < characters.size(); ++i) {
        const char32_t character = characters[i];
        if (character == U'\r' && i + 1 < characters.size() && characters[i + 1] == U'\n') continue; // the "\n" types the Enter

        // Never a look-alike key of the layout (keypad, level 3)
        if (character == U'\n' || character == U'\r') {taps.push_back(press({EV_ENTER, false, false})); continue;}
        if (character == U'\t') {taps.push_back(press({EV_TAB, false, false})); continue;}
        if (character == U' ') {taps.push_back(press({EV_SPACE, false, false})); continue;}

        // Layout unknown: ASCII through the US layout
        if (!layout.isLoaded()) {
            const std::optional<x::desktop::TextKey> key = x::desktop::text_key(character);
            if (key) taps.push_back(press({x::desktop::key_info(key->code)->evdev, key->shift, false}));
            else ++lost;
            continue;
        }

        if (const std::optional<x::desktop::LayoutKey> key = layout.find(character)) {taps.push_back(press(*key)); continue;}
        if (!press_dead(taps, layout, character) && !press_code(taps, layout, character)) ++lost;
    }
    if (dropped != nullptr) *dropped = lost;
    return taps;
}
