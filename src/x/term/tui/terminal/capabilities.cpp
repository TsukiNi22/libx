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
##  @file capabilities.cpp

File Description:
##  What the terminal can do, read from the environment
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/tui/terminal/capabilities.hpp"
#include <functional>
#include <algorithm>
#include <cctype>
#include <array>

#ifdef _WIN32
    static constexpr bool WINDOWS = true;
#else
    static constexpr bool WINDOWS = false;
#endif

// TERM or TERM_PROGRAM of terminals known for their true colors
static constexpr std::array<std::string_view, 7> TRUE_COLOR_TERMS = {"xterm-kitty", "alacritty", "foot", "wezterm", "xterm-ghostty", "contour", "iterm2"};
static constexpr std::array<std::string_view, 5> TRUE_COLOR_PROGRAMS = {"iTerm.app", "WezTerm", "vscode", "ghostty", "Hyper"};

static constexpr std::array<std::string_view, 12> COLOR_TERMS = {"xterm", "screen", "tmux", "rxvt", "linux", "ansi", "cygwin", "putty", "konsole", "gnome", "st", "cons25"};

static std::string lower_(std::string_view text)
{
    std::string out(text);

    for (char& c: out)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

static x::term::Depth depth_(const std::string& term, const std::string& color_term, const std::string& program)
{
    const std::function<bool(std::string_view)> starts = [&term](std::string_view prefix) {return term.starts_with(prefix);};

    if (color_term == "truecolor" || color_term == "24bit" || term.find("direct") != std::string::npos
        || std::find(TRUE_COLOR_PROGRAMS.begin(), TRUE_COLOR_PROGRAMS.end(), program) != TRUE_COLOR_PROGRAMS.end()
        || std::any_of(TRUE_COLOR_TERMS.begin(), TRUE_COLOR_TERMS.end(), starts))
        return x::term::Depth::TrueColor;
    if (term.find("256") != std::string::npos) return x::term::Depth::Ansi256;
    if (term.find("color") != std::string::npos || std::any_of(COLOR_TERMS.begin(), COLOR_TERMS.end(), starts)) return x::term::Depth::Ansi16;
    return x::term::Depth::None;
}

static void override_(x::term::Capabilities& capabilities, const std::string& word)
{
    if (word == "ascii") capabilities.unicode = false;
    else if (word == "unicode" || word == "utf8") capabilities.unicode = true;
    else if (word == "mono" || word == "no-color" || word == "nocolor") capabilities.depth = x::term::Depth::None;
    else if (word == "16") capabilities.depth = x::term::Depth::Ansi16;
    else if (word == "256") capabilities.depth = x::term::Depth::Ansi256;
    else if (word == "truecolor" || word == "24bit") capabilities.depth = x::term::Depth::TrueColor;
    else if (word == "no-mouse" || word == "nomouse") capabilities.mouse = false;
    else if (word == "mouse") capabilities.mouse = true;
    else if (word == "ansi") capabilities.ansi = true;
}

x::term::Capabilities x::term::parse_capabilities(const x::term::Environment& environment, std::string_view overrides, const bool windows)
{
    const std::function<std::string(std::string_view)> value = [&environment](std::string_view name) {return environment(name).value_or("");};
    const std::string term = value("TERM");
    x::term::Capabilities capabilities;

    capabilities.ansi = !term.empty() && term != "dumb" && term != "unknown";
    capabilities.depth = depth_(term, value("COLORTERM"), value("TERM_PROGRAM"));
    // The console of Linux and the old hardware ones have neither a mouse nor the drawing characters
    const bool console = term.starts_with("vt") || term == "cons25";
    capabilities.mouse = capabilities.ansi && term != "linux" && !console;

    std::string locale = value("LC_ALL");
    if (locale.empty()) locale = value("LC_CTYPE");
    if (locale.empty()) locale = value("LANG");
    locale = lower_(locale);
    if (windows || locale.empty()) capabilities.unicode = !console;
    else capabilities.unicode = locale.find("utf-8") != std::string::npos || locale.find("utf8") != std::string::npos;

    if (!capabilities.ansi || !value("NO_COLOR").empty()) capabilities.depth = x::term::Depth::None;

    // What the user says wins
    std::string word;
    for (const char c: std::string(overrides) + " ") {
        if (c != ' ' && c != ',') {word += c; continue;}
        override_(capabilities, lower_(word));
        word.clear();
    }
    return capabilities;
}

x::term::Capabilities x::term::detect_capabilities(std::string_view override_variable)
{
    const x::term::Environment environment = [variables = x::app::process_environment()](std::string_view name) -> std::optional<std::string> {
        const std::optional<std::string> value = variables(name);

        if (value) return value;
        // A console of Windows has no TERM: the one of this library turns the escapes on, true colors included
        if (WINDOWS && name == "TERM") return std::string("xterm-direct");
        return std::nullopt;
    };
    const std::string overrides = override_variable.empty() ? std::string{} : environment(override_variable).value_or("");

    return x::term::parse_capabilities(environment, overrides, WINDOWS);
}
