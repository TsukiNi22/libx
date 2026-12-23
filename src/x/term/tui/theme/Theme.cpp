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
##  @file Theme.cpp

File Description:
##  Styles of a terminal interface
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/term/tui/theme/Theme.hpp"
#include "x/design/colors.hpp"
#include <functional>
#include <algorithm>
#include <utility>
#include <array>

// <name, color of the theme>
static constexpr std::array<std::pair<std::string_view, x::term::Color x::term::Theme::*>, 14> NAMES = {{
    {"bg", &x::term::Theme::bg},
    {"surface", &x::term::Theme::surface},
    {"text", &x::term::Theme::text},
    {"muted", &x::term::Theme::muted},
    {"dim", &x::term::Theme::dim},
    {"line", &x::term::Theme::dim},
    {"border", &x::term::Theme::border},
    {"accent", &x::term::Theme::accent},
    {"accent_soft", &x::term::Theme::accent_soft},
    {"accent_text", &x::term::Theme::accent_text},
    {"ok", &x::term::Theme::ok},
    {"warn", &x::term::Theme::warn},
    {"danger", &x::term::Theme::danger},
    {"info", &x::term::Theme::info},
}};

static x::term::Color color_(const x::design::Rgb value)
{
    return x::term::Color::rgb((static_cast<std::uint32_t>(value.r) << 16) | (static_cast<std::uint32_t>(value.g) << 8) | value.b);
}

static x::term::Theme theme_(const x::design::Scheme scheme)
{
    const std::function<x::term::Color(const x::design::Color)> color = [scheme](const x::design::Color name) {return color_(x::design::color(scheme, name));};
    x::term::Theme theme;

    theme.bg = color(x::design::Color::Bg);
    theme.surface = color(x::design::Color::Surface);
    theme.text = color(x::design::Color::Text);
    theme.muted = color(x::design::Color::Muted);
    theme.dim = color(x::design::Color::Line);
    theme.border = color(x::design::Color::Border);
    theme.accent = color(x::design::Color::Accent);
    theme.accent_soft = color(x::design::Color::AccentSoft);
    theme.accent_text = color(x::design::Color::AccentText);
    theme.ok = color(x::design::Color::Ok);
    theme.warn = color(x::design::Color::Warn);
    theme.danger = color(x::design::Color::Danger);
    theme.info = color_(x::design::terminal_color(scheme, 4));
    return theme;
}

x::term::Color x::term::Theme::tone(const x::term::Tone tone) const
{
    switch (tone) {
        case x::term::Tone::Muted:  return this->muted;
        case x::term::Tone::Accent: return this->accent;
        case x::term::Tone::Info:   return this->info;
        case x::term::Tone::Ok:     return this->ok;
        case x::term::Tone::Warn:   return this->warn;
        case x::term::Tone::Danger: return this->danger;
        case x::term::Tone::Normal: break;
    }
    return this->text;
}

x::term::Style x::term::Theme::style(const x::term::Tone tone) const
{
    return {this->tone(tone), this->bg, 0};
}

x::term::Style x::term::Theme::selected(void) const
{
    if (this->mono) return {{}, {}, static_cast<std::uint8_t>(x::term::Attribute::Inverse)};
    return {this->accent, this->accent_soft, static_cast<std::uint8_t>(x::term::Attribute::Bold)};
}

x::term::Theme x::term::dark_theme(void) // xstyle: ignore CPP-SINGLE-STATEMENT (theme_ is private to this file)
{
    return theme_(x::design::Scheme::Dark);
}

x::term::Theme x::term::light_theme(void) // xstyle: ignore CPP-SINGLE-STATEMENT (theme_ is private to this file)
{
    return theme_(x::design::Scheme::Light);
}

x::term::Theme x::term::fit_theme(x::term::Theme theme, const x::term::Capabilities& capabilities)
{
    if (capabilities.depth == x::term::Depth::None) theme.mono = true;
    return theme;
}

x::term::Theme x::term::load_theme(const x::app::Value& colors, x::term::Theme base)
{
    if (colors.is_null()) return base;
    if (!colors.is_object()) throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "the colors of a theme are an object");

    for (const auto &[key, value]: colors.items()) {
        std::string name = key;
        std::replace(name.begin(), name.end(), '-', '_');
        const auto it = std::find_if(NAMES.begin(), NAMES.end(), [&name](const std::pair<std::string_view, x::term::Color x::term::Theme::*>& entry) {return entry.first == name;});

        if (it == NAMES.end()) continue; // a color of another interface
        const std::string text = value.is_string() ? value.get<std::string>() : "";
        const std::optional<std::uint32_t> rgb = x::term::parse_hex(text);

        if (!rgb && text != "default") throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "color \"" + key + "\": \"#rrggbb\" or \"default\"");
        base.*(it->second) = rgb ? x::term::Color::rgb(*rgb) : x::term::Color{};
    }
    return base;
}
