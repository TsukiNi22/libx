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
##  @file layout.cpp

File Description:
##  Width, cut and wrap of a text in cells
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/text/unicode.hpp"
#include "x/term/text/layout.hpp"
#include <functional>
#include <algorithm>

int x::term::text_width(std::string_view text)
{
    std::size_t pos = 0;
    int total = 0;

    while (pos < text.size())
        total += x::term::char_width(x::term::decode_utf8(text, pos));
    return total;
}

std::string x::term::fit_text(std::string_view text, const int max)
{
    std::string out;
    std::size_t pos = 0;
    int used = 0;

    if (max <= 0) return out;
    if (x::term::text_width(text) <= max) return std::string(text);
    while (pos < text.size()) {
        const char32_t ch = x::term::decode_utf8(text, pos);
        const int width = x::term::char_width(ch);

        if (used + width > max - 1) break;
        x::term::encode_utf8(ch, out);
        used += width;
    }
    out += "…";
    return out;
}

std::string x::term::pad_text(std::string_view text, const int max, const bool right)
{
    const std::string cut = x::term::fit_text(text, max);
    const std::string spaces(static_cast<std::size_t>(std::max(max - x::term::text_width(cut), 0)), ' ');

    return right ? spaces + cut : cut + spaces;
}

std::vector<std::string> x::term::wrap_text(std::string_view text, const int max)
{
    const int limit = std::max(max, 1);
    std::vector<std::string> lines;
    std::string line;
    std::string word;
    std::size_t pos = 0;
    int line_width = 0;
    int word_width = 0;

    const std::function<void(void)> flush_line = [&](void) {
        lines.push_back(std::move(line));
        line.clear();
        line_width = 0;
    };
    const std::function<void(void)> flush_word = [&](void) {
        if (word.empty()) return;
        if (line_width > 0 && line_width + 1 + word_width > limit) flush_line();
        if (line_width > 0) {line += ' '; ++line_width;}
        line += word;
        line_width += word_width;
        word.clear();
        word_width = 0;
    };

    while (pos < text.size()) {
        const char32_t ch = x::term::decode_utf8(text, pos);

        if (ch == U'\n') {flush_word(); flush_line();}
        else if (ch == U' ' || ch == U'\t' || ch == U'\r') flush_word();
        else {
            const int width = x::term::char_width(ch);

            // A word longer than a line is cut
            if (word_width + width > limit) {
                flush_word();
                if (line_width > 0) flush_line();
            }
            x::term::encode_utf8(ch, word);
            word_width += width;
        }
    }
    flush_word();
    if (!line.empty() || lines.empty()) flush_line();
    return lines;
}
