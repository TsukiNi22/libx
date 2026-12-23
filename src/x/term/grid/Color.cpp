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
##  @file Color.cpp

File Description:
##  Colors of a cell and their fallback by depth
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/grid/Color.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>

static int channel_(const std::uint32_t rgb, const int shift)
{
    return static_cast<int>((rgb >> shift) & 0xFF);
}

static long distance_(const std::uint32_t a, const std::uint32_t b)
{
    const long red = channel_(a, 16) - channel_(b, 16);
    const long green = channel_(a, 8) - channel_(b, 8);
    const long blue = channel_(a, 0) - channel_(b, 0);

    return red * red + green * green + blue * blue;
}

// Level of the 6x6x6 cube closest to a channel
static int level_(const int value)
{
    if (value < 48) return 0;
    if (value < 115) return 1;
    return (value - 35) / 40;
}

std::uint32_t x::term::palette_color(const std::uint8_t index, const x::design::Scheme scheme)
{
    const x::design::Rgb value = x::design::terminal_color(scheme, index);

    return (static_cast<std::uint32_t>(value.r) << 16) | (static_cast<std::uint32_t>(value.g) << 8) | value.b;
}

std::uint32_t x::term::to_rgb(const x::term::Color color, const std::uint32_t fallback)
{
    switch (color.kind()) {
        case x::term::ColorKind::Indexed: return x::term::palette_color(static_cast<std::uint8_t>(color.value()));
        case x::term::ColorKind::Rgb:     return color.value();
        case x::term::ColorKind::Default: break;
    }
    return fallback;
}

std::uint8_t x::term::nearest_256(const std::uint32_t rgb)
{
    // The closest of the cube and of the gray ramp
    const int cube = 16 + 36 * level_(channel_(rgb, 16)) + 6 * level_(channel_(rgb, 8)) + level_(channel_(rgb, 0));
    const int mean = (channel_(rgb, 16) + channel_(rgb, 8) + channel_(rgb, 0)) / 3;
    const int gray = 232 + std::clamp((mean - 3) / 10, 0, 23);
    const bool closer = distance_(rgb, x::term::palette_color(static_cast<std::uint8_t>(gray))) < distance_(rgb, x::term::palette_color(static_cast<std::uint8_t>(cube)));

    return static_cast<std::uint8_t>(closer ? gray : cube);
}

std::uint8_t x::term::nearest_16(const std::uint32_t rgb)
{
    std::uint8_t best = 0;

    for (std::uint8_t index = 1; index < 16; ++index) {
        if (distance_(rgb, x::term::palette_color(index)) < distance_(rgb, x::term::palette_color(best))) best = index;
    }
    return best;
}

std::uint32_t x::term::blend(const std::uint32_t from, const std::uint32_t to, const double ratio)
{
    const double part = std::clamp(ratio, 0.0, 1.0);
    std::uint32_t mixed = 0;

    for (const int shift: {16, 8, 0})
        mixed |= static_cast<std::uint32_t>(std::lround(channel_(from, shift) * (1.0 - part) + channel_(to, shift) * part)) << shift;
    return mixed;
}

std::optional<std::uint32_t> x::term::parse_hex(std::string_view text)
{
    std::uint32_t value = 0;

    if (text.size() != 7 || text[0] != '#') return std::nullopt;
    const std::from_chars_result result = std::from_chars(text.data() + 1, text.data() + text.size(), value, 16);
    if (result.ec != std::errc() || result.ptr != text.data() + text.size()) return std::nullopt;
    return value;
}
