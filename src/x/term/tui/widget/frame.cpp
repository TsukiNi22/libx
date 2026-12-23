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
##  @file frame.cpp

File Description:
##  Frames, titles and bars
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/tui/widget/frame.hpp"
#include "x/term/text/unicode.hpp"
#include "x/term/text/layout.hpp"
#include <algorithm>
#include <array>

struct Glyphs {
    char32_t top_left;
    char32_t top_right;
    char32_t bottom_left;
    char32_t bottom_right;
    char32_t horizontal;
    char32_t vertical;
};

// In the order of x::term::Border
static constexpr std::array<Glyphs, 4> BORDERS = {{
    {U'╭', U'╮', U'╰', U'╯', U'─', U'│'},
    {U'┌', U'┐', U'└', U'┘', U'─', U'│'},
    {U'╔', U'╗', U'╚', U'╝', U'═', U'║'},
    {U'+', U'+', U'+', U'+', U'-', U'|'},
}};

static constexpr int HINT_SPACE = 2; // between two hints

x::term::Rect x::term::draw_frame(x::term::Grid& grid, const x::term::Rect& area, std::string_view title, const x::term::Theme& theme, const x::term::Border border, std::string_view note)
{
    if (area.w < 2 || area.h < 2) return {area.x, area.y, 0, 0};
    const Glyphs& glyphs = BORDERS[static_cast<std::size_t>(border)];
    const x::term::Style line{theme.border, theme.bg, 0};
    const int right = area.x + area.w - 1;
    const int bottom = area.y + area.h - 1;

    grid.fill(area, theme.style(), U' ');
    grid.fill({area.x + 1, area.y, area.w - 2, 1}, line, glyphs.horizontal);
    grid.fill({area.x + 1, bottom, area.w - 2, 1}, line, glyphs.horizontal);
    grid.fill({area.x, area.y + 1, 1, area.h - 2}, line, glyphs.vertical);
    grid.fill({right, area.y + 1, 1, area.h - 2}, line, glyphs.vertical);
    grid.put(area.x, area.y, glyphs.top_left, line);
    grid.put(right, area.y, glyphs.top_right, line);
    grid.put(area.x, bottom, glyphs.bottom_left, line);
    grid.put(right, bottom, glyphs.bottom_right, line);

    int used = area.x + 2; // first column free of the top border
    if (!title.empty() && area.w > 6) {
        const std::string text = " " + x::term::fit_text(title, area.w - 6) + " ";

        used = grid.text(area.x + 2, area.y, text, theme.style(x::term::Tone::Accent).with(x::term::Attribute::Bold));
    }
    if (!note.empty()) {
        const std::string text = " " + std::string(note) + " ";
        const int x = right - 1 - x::term::text_width(text);

        if (x > used) grid.text(x, area.y, text, theme.style(x::term::Tone::Muted));
    }
    return {area.x + 2, area.y + 1, std::max(area.w - 4, 0), area.h - 2};
}

void x::term::draw_hints(x::term::Grid& grid, const x::term::Rect& row, std::span<const x::term::Hint> hints, const x::term::Theme& theme, x::term::Hits* hits)
{
    int x = row.x;

    if (row.h <= 0) return;
    for (const x::term::Hint& hint: hints) {
        const int width = x::term::text_width(hint.key) + 1 + x::term::text_width(hint.label);

        if (x + width > row.x + row.w) continue; // a shorter one after may still fit
        const int after = grid.text(x, row.y, hint.key, theme.style(x::term::Tone::Accent).with(x::term::Attribute::Bold));

        grid.text(after + 1, row.y, hint.label, theme.style(x::term::Tone::Muted));
        if (hits != nullptr && hint.action) hits->add({x, row.y, width, 1}, hint.action);
        x += width + HINT_SPACE;
    }
}

void x::term::draw_tabs(x::term::Grid& grid, const x::term::Rect& row, std::span<const std::string> names, const std::size_t active, const x::term::Theme& theme, x::term::Hits* hits, const std::function<void(std::size_t)>& select)
{
    if (row.h <= 0 || names.empty()) return;

    // The first tabs leave the row when the active one would not fit
    const std::size_t shown = std::min(active, names.size() - 1);
    std::size_t first = shown;
    int width = x::term::text_width(names[shown]) + 2;
    while (first > 0 && width + x::term::text_width(names[first - 1]) + 3 <= row.w) {
        --first;
        width += x::term::text_width(names[first]) + 3;
    }

    int x = row.x;
    for (std::size_t i = first; i < names.size() && x < row.x + row.w; ++i) {
        const std::string name = " " + x::term::fit_text(names[i], std::max(row.x + row.w - x - 2, 0)) + " ";
        const x::term::Style style = i == active ? theme.selected() : theme.style(x::term::Tone::Muted);
        const int after = grid.text(x, row.y, name, style, row.x + row.w - x);

        if (hits != nullptr && select) hits->add({x, row.y, after - x, 1}, [select, i](void) {select(i);});
        x = after + 1;
    }
}

int x::term::draw_message(x::term::Grid& grid, const x::term::Rect& area, std::string_view text, const x::term::Tone tone, const x::term::Theme& theme)
{
    std::string_view icon;

    switch (tone) {
        case x::term::Tone::Ok:     icon = "✓ "; break;
        case x::term::Tone::Warn:   icon = "! "; break;
        case x::term::Tone::Danger: icon = "✕ "; break;
        case x::term::Tone::Info:   icon = "i "; break;
        default: break;
    }
    if (area.empty()) return 0;
    const int indent = x::term::text_width(icon);
    const std::vector<std::string> lines = x::term::wrap_text(text, area.w - indent);
    const int rows = std::min(static_cast<int>(lines.size()), area.h);

    grid.text(area.x, area.y, icon, theme.style(tone), area.w);
    for (int y = 0; y < rows; ++y)
        grid.text(area.x + indent, area.y + y, lines[static_cast<std::size_t>(y)], theme.style(tone), area.w - indent);
    return rows;
}
