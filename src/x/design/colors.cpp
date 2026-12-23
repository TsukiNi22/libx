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
##  @file colors.cpp

File Description:
##  Colors of the design: lookup, terminal palette and contrast
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/design/colors.hpp"
#include <functional>
#include <algorithm>
#include <format>
#include <array>
#include <cmath>

// Relative luminance of WCAG 2
static double luminance(const x::design::Rgb value)
{
    const std::function<double(const std::uint8_t)> linear = [](const std::uint8_t channel) {
        const double c = channel / 255.0;
        return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
    };

    return 0.2126 * linear(value.r) + 0.7152 * linear(value.g) + 0.0722 * linear(value.b);
}

x::design::Mode x::design::parse_mode(std::string_view name)
{
    if (name == "light") return x::design::Mode::Light;
    if (name == "dark") return x::design::Mode::Dark;
    return x::design::Mode::Auto;
}

std::string_view x::design::mode_name(const x::design::Mode mode)
{
    switch (mode) {
        case x::design::Mode::Light: return "light";
        case x::design::Mode::Dark:  return "dark";
        default:                     return "system";
    }
}

x::design::Rgb x::design::color(const x::design::Scheme scheme, const x::design::Color name)
{
    const std::size_t index = static_cast<std::size_t>(name);

    return x::design::rgb(scheme == x::design::Scheme::Dark ? x::design::dark_colors.at(index) : x::design::light_colors.at(index));
}

std::optional<x::design::Color> x::design::find_color(std::string_view name)
{
    const auto it = std::ranges::find(x::design::color_names, name);

    if (it == x::design::color_names.end()) return std::nullopt;
    return static_cast<x::design::Color>(it - x::design::color_names.begin());
}

x::design::Rgb x::design::terminal_color(const x::design::Scheme scheme, const int index)
{
    static constexpr std::array<std::uint8_t, 6> CUBE = {0, 95, 135, 175, 215, 255};

    if (index < 0 || index > 255) return x::design::color(scheme, x::design::Color::TerminalFg);
    if (index < 16) return x::design::rgb((scheme == x::design::Scheme::Dark ? x::design::dark_ansi : x::design::light_ansi)[static_cast<std::size_t>(index)]);
    if (index < 232) {
        const int value = index - 16;
        return {CUBE[static_cast<std::size_t>(value / 36)], CUBE[static_cast<std::size_t>((value / 6) % 6)], CUBE[static_cast<std::size_t>(value % 6)]};
    }

    const std::uint8_t gray = static_cast<std::uint8_t>(8 + (index - 232) * 10);
    return {gray, gray, gray};
}

double x::design::contrast(const x::design::Rgb a, const x::design::Rgb b)
{
    const double first = luminance(a);
    const double second = luminance(b);

    return (std::max(first, second) + 0.05) / (std::min(first, second) + 0.05);
}
