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
##  @file xkb.cpp

File Description:
##  Keyboard layout of the session, compiled by libxkbcommon
\**************************************************************/

#define _Attribute
#define _Exception
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/input/backends.hpp"
#include "x/app/process/Command.hpp"
#include <linux/input-event-codes.h>
#include <optional>
#include <cstdlib>
#include <fstream>
#include <bit>

//----------------------------------------------------------------//
/* DEFINE */

/* xkbcommon: values of its stable ABI */
#define XKB_OFFSET 8 // an xkb keycode is the evdev code + 8
#define DEAD_FIRST 0xfe50 // XK_dead_grave
#define DEAD_LAST 0xfe62
#define MASKS 8

#define TOOL_TIMEOUT std::chrono::milliseconds(1500) // of gsettings and localectl

//----------------------------------------------------------------//
/* STRUCT */

struct RuleNames {
    const char* rules;
    const char* model;
    const char* layout;
    const char* variant;
    const char* options;
};

struct XkbLibrary {
    utils::encapsulation::SharedObject object{"libxkbcommon.so.0"};

    template<typename Fn>
    Fn load(const char* symbol) {return this->object.loadFunction<Fn>(symbol);};

    void* (*contextNew)(int) = load<void* (*)(int)>("xkb_context_new");
    void (*contextUnref)(void*) = load<void (*)(void*)>("xkb_context_unref");
    void* (*keymapNew)(void*, const RuleNames*, int) = load<void* (*)(void*, const RuleNames*, int)>("xkb_keymap_new_from_names");
    void (*keymapUnref)(void*) = load<void (*)(void*)>("xkb_keymap_unref");
    std::uint32_t (*minKeycode)(void*) = load<std::uint32_t (*)(void*)>("xkb_keymap_min_keycode");
    std::uint32_t (*maxKeycode)(void*) = load<std::uint32_t (*)(void*)>("xkb_keymap_max_keycode");
    std::uint32_t (*levels)(void*, std::uint32_t, std::uint32_t) = load<std::uint32_t (*)(void*, std::uint32_t, std::uint32_t)>("xkb_keymap_num_levels_for_key");
    int (*symbols)(void*, std::uint32_t, std::uint32_t, std::uint32_t, const std::uint32_t**) = load<int (*)(void*, std::uint32_t, std::uint32_t, std::uint32_t, const std::uint32_t**)>("xkb_keymap_key_get_syms_by_level");
    std::size_t (*masks)(void*, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t*, std::size_t) = load<std::size_t (*)(void*, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t*, std::size_t)>("xkb_keymap_key_get_mods_for_level");
    std::uint32_t (*modifier)(void*, const char*) = load<std::uint32_t (*)(void*, const char*)>("xkb_keymap_mod_get_index");
    std::uint32_t (*toUtf32)(std::uint32_t) = load<std::uint32_t (*)(std::uint32_t)>("xkb_keysym_to_utf32");
};

struct LayoutName {
    std::string layout;
    std::string variant;
};

//----------------------------------------------------------------//
/* TOOLS */

// "fr+oss" of GNOME is the layout and its variant
_cold static LayoutName split_name(const std::string& name)
{
    const std::size_t plus = name.find('+');

    if (plus == std::string::npos) return {name, ""};
    return {name.substr(0, plus), name.substr(plus + 1)};
}

// "[('xkb', 'fr+oss'), ('ibus', 'x')]": the first xkb source
_cold static std::optional<LayoutName> gnome_layout(void)
{
    for (const char* key: {"mru-sources", "sources"}) {
        const x::app::CommandResult result = x::app::run_command("gsettings", {"get", "org.gnome.desktop.input-sources", key}, {.timeout = TOOL_TIMEOUT, .errors = x::app::ErrorOutput::Dropped});
        const std::size_t found = result.output.find("'xkb'");
        if (result.code != 0 || found == std::string::npos) continue;
        const std::size_t open = result.output.find('\'', found + 5);
        const std::size_t close = open == std::string::npos ? open : result.output.find('\'', open + 1);
        if (close != std::string::npos) return split_name(result.output.substr(open + 1, close - open - 1));
    }
    return std::nullopt;
}

// First item of the comma list of a "Key=a,b" or "Key: a,b" line, "" = absent
_cold static std::string first_of(const std::string& text, const std::string& key)
{
    const std::size_t found = text.find(key);

    if (found == std::string::npos) return "";

    std::size_t start = found + key.size();
    while (start < text.size() && text[start] == ' ') ++start;
    return text.substr(start, text.find_first_of(",\n", start) - start);
}

_cold static std::optional<LayoutName> kde_layout(void)
{
    const char* config = std::getenv("XDG_CONFIG_HOME");
    const char* home = std::getenv("HOME");
    std::string path;

    if (config != nullptr) path = std::string(config) + "/kxkbrc";
    else if (home != nullptr) path = std::string(home) + "/.config/kxkbrc";

    std::ifstream file(path);
    const std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const std::string layout = first_of(content, "\nLayoutList=");
    if (layout.empty()) return std::nullopt;
    return LayoutName{layout, first_of(content, "\nVariantList=")};
}

_cold static std::optional<LayoutName> system_layout(const x::desktop::Session& session)
{
    if (session.compositor == x::desktop::Compositor::Gnome)
        if (std::optional<LayoutName> name = gnome_layout()) return name;
    if (session.compositor == x::desktop::Compositor::Kde)
        if (std::optional<LayoutName> name = kde_layout()) return name;

    const char* layout = std::getenv("XKB_DEFAULT_LAYOUT");
    const char* variant = std::getenv("XKB_DEFAULT_VARIANT");
    if (layout != nullptr && *layout != '\0') {
        const std::string names = layout;
        const std::string variants = variant != nullptr ? variant : "";
        return LayoutName{names.substr(0, names.find(',')), variants.substr(0, variants.find(','))};
    }

    const x::app::CommandResult status = x::app::run_command("localectl", {"status"}, {.timeout = TOOL_TIMEOUT, .errors = x::app::ErrorOutput::Dropped});
    const std::string found = first_of(status.output, "X11 Layout:");
    if (status.code != 0 || found.empty()) return std::nullopt;
    return LayoutName{found, first_of(status.output, "X11 Variant:")};
}

// The fewest of shift and altgr giving this level, nullopt when it needs another modifier
_cold static std::optional<x::desktop::LayoutKey> key_of(const std::uint32_t* masks, const std::size_t count, const std::uint32_t shift, const std::uint32_t altgr)
{
    std::optional<std::uint32_t> best;

    for (std::size_t i = 0; i < count; ++i) {
        if ((masks[i] & ~(shift | altgr)) != 0) continue;
        if (!best || std::popcount(masks[i]) < std::popcount(*best)) best = masks[i];
    }
    if (!best) return std::nullopt;
    return x::desktop::LayoutKey{0, (*best & shift) != 0, (*best & altgr) != 0};
}

_cold static void read_keymap(const XkbLibrary& xkb, void* keymap, x::desktop::Layout& layout)
{
    const std::uint32_t shiftIndex = xkb.modifier(keymap, "Shift");
    const std::uint32_t altgrIndex = xkb.modifier(keymap, "Mod5");
    const std::uint32_t shift = shiftIndex < 32 ? 1u << shiftIndex : 0;
    const std::uint32_t altgr = altgrIndex < 32 ? 1u << altgrIndex : 0;
    const std::uint32_t last = xkb.maxKeycode(keymap);

    for (std::uint32_t keycode = xkb.minKeycode(keymap); keycode <= last; ++keycode) {
        if (keycode <= XKB_OFFSET || keycode - XKB_OFFSET >= KEY_MICMUTE) continue;
        const std::uint32_t levels = xkb.levels(keymap, keycode, 0);
        for (std::uint32_t level = 0; level < levels; ++level) {
            const std::uint32_t* symbols = nullptr;
            std::uint32_t masks[MASKS];
            if (xkb.symbols(keymap, keycode, 0, level, &symbols) != 1) continue;

            std::optional<x::desktop::LayoutKey> key = key_of(masks, xkb.masks(keymap, keycode, 0, level, masks, MASKS), shift, altgr);
            if (!key && level != 0) continue;
            if (!key) key = x::desktop::LayoutKey{};
            key->evdev = static_cast<int>(keycode - XKB_OFFSET);

            const std::uint32_t character = xkb.toUtf32(symbols[0]);
            if (symbols[0] >= DEAD_FIRST && symbols[0] <= DEAD_LAST) layout.addDead(symbols[0], *key);
            else if (character >= 0x20 && character != 0x7F) layout.add(static_cast<char32_t>(character), *key);
        }
    }
}

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::Layout x::desktop::load_session_layout(const x::desktop::Session& session)
{
    const std::optional<LayoutName> name = system_layout(session);
    x::desktop::Layout layout;

    if (!name || name->layout.empty()) return layout;
    try {
        const XkbLibrary xkb;
        const RuleNames names = {"evdev", "pc105", name->layout.c_str(), name->variant.c_str(), nullptr};
        void* context = xkb.contextNew(0);
        if (context == nullptr) return layout;
        void* keymap = xkb.keymapNew(context, &names, 0);
        if (keymap != nullptr) {
            read_keymap(xkb, keymap, layout);
            layout.setName(name->variant.empty() ? name->layout : name->layout + "(" + name->variant + ")");
            xkb.keymapUnref(keymap);
        }
        xkb.contextUnref(context);
    } catch (const utils::exception::IException& e) {
        layout.clear(); // no libxkbcommon: the US layout is used
    }
    return layout;
}
