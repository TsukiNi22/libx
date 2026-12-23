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
##  @file sgr.cpp

File Description:
##  Colors and attributes of the SGR sequences
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/vt/Vt.hpp"
#include <algorithm>
#include <utility>
#include <array>

// <SGR code, attribute it sets>
static constexpr std::array<std::pair<int, x::term::Attribute>, 9> SET = {{
    {1, x::term::Attribute::Bold},
    {2, x::term::Attribute::Dim},
    {3, x::term::Attribute::Italic},
    {4, x::term::Attribute::Underline},
    {5, x::term::Attribute::Blink},
    {7, x::term::Attribute::Inverse},
    {8, x::term::Attribute::Hidden},
    {9, x::term::Attribute::Strike},
    {21, x::term::Attribute::Underline}, // double underline
}};

// <SGR code, attribute it clears>
static constexpr std::array<std::pair<int, x::term::Attribute>, 8> CLEARED = {{
    {22, x::term::Attribute::Bold},
    {22, x::term::Attribute::Dim},
    {23, x::term::Attribute::Italic},
    {24, x::term::Attribute::Underline},
    {25, x::term::Attribute::Blink},
    {27, x::term::Attribute::Inverse},
    {28, x::term::Attribute::Hidden},
    {29, x::term::Attribute::Strike},
}};

static std::uint8_t byte_of_(const int value)
{
    return static_cast<std::uint8_t>(std::clamp(value, 0, 255));
}

// The numbers of one parameter and its ':' sub parameters, 0 for an empty one
static std::vector<int> group_(std::string_view group)
{
    std::vector<int> out{0};

    for (const char c: group) {
        if (c >= '0' && c <= '9') out.back() = std::min(out.back() * 10 + (c - '0'), 100000);
        else out.push_back(0);
    }
    return out;
}

/*
 * The color after 38, 48 or 58: ";5;n", ";2;r;g;b", ":5:n", ":2:r:g:b" or ":2::r:g:b" (color space).
 * `values` starts with the 38, `index` is moved on what was used of the next ';' parameters
*/
static bool color_(std::vector<int> values, const std::vector<std::vector<int>>& groups, std::size_t& index, x::term::Color& color)
{
    if (values.size() == 1) { // ';' form: the values are the next parameters
        while (values.size() < 5 && index + 1 < groups.size()) {
            values.push_back(groups[++index].front());
            if (values.size() == (values[1] == 5 ? 3U : 5U) || (values[1] != 2 && values[1] != 5)) break;
        }
    } else if (values.size() > 5 && values[1] == 2)
        values.erase(values.begin() + 2); // color space id

    if (values.size() >= 3 && values[1] == 5) {
        color = x::term::Color::indexed(byte_of_(values[2]));
        return true;
    }
    if (values.size() >= 5 && values[1] == 2) {
        color = x::term::Color::rgb((static_cast<std::uint32_t>(byte_of_(values[2])) << 16) | (static_cast<std::uint32_t>(byte_of_(values[3])) << 8) | byte_of_(values[4]));
        return true;
    }
    return false;
}

void x::term::Vt::sgr_(std::string_view body)
{
    std::vector<std::vector<int>> groups;
    std::size_t start = 0;

    while (start <= body.size()) {
        const std::size_t end = std::min(body.find(';', start), body.size());

        groups.push_back(group_(body.substr(start, end - start)));
        start = end + 1;
    }

    for (std::size_t i = 0; i < groups.size(); ++i) {
        const std::vector<int>& values = groups[i];
        const int code = values.front();
        x::term::Color color;

        if (code == 0) this->_pen = {};
        else if (code == 4 && values.size() > 1) this->_pen.set(x::term::Attribute::Underline, values[1] != 0); // underline styles
        else if (code >= 30 && code <= 37) this->_pen.fg = x::term::Color::indexed(byte_of_(code - 30));
        else if (code >= 40 && code <= 47) this->_pen.bg = x::term::Color::indexed(byte_of_(code - 40));
        else if (code >= 90 && code <= 97) this->_pen.fg = x::term::Color::indexed(byte_of_(code - 90 + 8));
        else if (code >= 100 && code <= 107) this->_pen.bg = x::term::Color::indexed(byte_of_(code - 100 + 8));
        else if (code == 39) this->_pen.fg = {};
        else if (code == 49) this->_pen.bg = {};
        else if (code == 38 || code == 48 || code == 58) { // 58: underline color, read but not kept
            if (!color_(values, groups, i, color)) continue;
            if (code == 38) this->_pen.fg = color;
            else if (code == 48) this->_pen.bg = color;
        } else {
            for (const auto &[set, attribute]: SET) {
                if (set == code) this->_pen.set(attribute, true);
            }
            for (const auto &[cleared, attribute]: CLEARED) {
                if (cleared == code) this->_pen.set(attribute, false);
            }
        }
    }
}
