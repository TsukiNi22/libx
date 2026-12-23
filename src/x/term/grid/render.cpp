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
##  @file render.cpp

File Description:
##  Escape sequences of the cells that changed
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/text/unicode.hpp"
#include "x/term/grid/render.hpp"
#include <utility>
#include <array>

// <attribute, SGR code>
static constexpr std::array<std::pair<x::term::Attribute, int>, 8> ATTRIBUTES = {{
    {x::term::Attribute::Bold, 1},
    {x::term::Attribute::Dim, 2},
    {x::term::Attribute::Italic, 3},
    {x::term::Attribute::Underline, 4},
    {x::term::Attribute::Blink, 5},
    {x::term::Attribute::Inverse, 7},
    {x::term::Attribute::Hidden, 8},
    {x::term::Attribute::Strike, 9},
}};

// The 16 first colors keep their codes: the terminal draws them with its own palette
static void append_basic_(const int index, const bool background, std::string& out)
{
    const int base = index < 8 ? (background ? 40 : 30) : (background ? 100 : 90);

    out += ";" + std::to_string(base + (index & 7));
}

static void append_color_(const x::term::Color color, const bool background, const x::term::Depth depth, std::string& out)
{
    if (color.isDefault() || depth == x::term::Depth::None) return;
    const std::string prefix = background ? ";48" : ";38";

    if (color.kind() == x::term::ColorKind::Indexed) {
        const int index = static_cast<int>(color.value());

        if (index < 16) append_basic_(index, background, out);
        else if (depth == x::term::Depth::Ansi16) append_basic_(x::term::nearest_16(x::term::palette_color(static_cast<std::uint8_t>(index))), background, out);
        else out += prefix + ";5;" + std::to_string(index);
        return;
    }
    const std::uint32_t rgb = color.value();

    if (depth == x::term::Depth::Ansi16) append_basic_(x::term::nearest_16(rgb), background, out);
    else if (depth == x::term::Depth::Ansi256) out += prefix + ";5;" + std::to_string(x::term::nearest_256(rgb));
    else out += prefix + ";2;" + std::to_string((rgb >> 16) & 0xFF) + ";" + std::to_string((rgb >> 8) & 0xFF) + ";" + std::to_string(rgb & 0xFF);
}

std::string x::term::sgr(const x::term::Style& style, const x::term::Depth depth)
{
    std::string out = "\x1b[0";

    for (const auto &[attribute, code]: ATTRIBUTES) {
        if (style.has(attribute)) out += ";" + std::to_string(code);
    }
    append_color_(style.fg, false, depth, out);
    append_color_(style.bg, true, depth, out);
    out += "m";
    return out;
}

void x::term::append_row(const x::term::Grid& grid, const int y, const x::term::Depth depth, const bool unicode, std::string& out)
{
    const x::term::Style* current = nullptr;

    for (const x::term::Cell& cell: grid.row(y)) {
        if (cell.ch == 0) continue; // right half of a wide character
        if (current == nullptr || !(*current == cell.style)) {
            out += x::term::sgr(cell.style, depth);
            current = &cell.style;
        }
        if (unicode) x::term::append_cell(cell, out);
        else {
            out += x::term::ascii_of(cell.ch);
            if (x::term::char_width(cell.ch) == 2) out += ' ';
        }
    }
    out += "\x1b[0m";
}

std::string x::term::render_row(const x::term::Grid& grid, const int y, const x::term::Depth depth, const bool unicode)
{
    std::string out;

    x::term::append_row(grid, y, depth, unicode, out);
    return out;
}
