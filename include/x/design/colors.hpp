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
##  @file colors.hpp

File Description:
##  Colors of design/colors.json: light / dark schemes and the 256 colors of a terminal
\**************************************************************/

#ifndef X_DESIGN_COLORS_H
    #define X_DESIGN_COLORS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "x/design/tables.hpp"  // x::design::Color (generated from design/*.json)
    #include <string_view>          // std::string_view
    #include <optional>             // std::optional
    #include <cstdint>              // std::uint8_t, std::uint32_t
    #include <string>               // std::string
    #include <format>               // std::format

namespace x::design { // namespace start

//----------------------------------------------------------------//
/* ENUM */

// Setting of the user: follow the system, or always one scheme
enum class Mode {
    Auto,
    Light,
    Dark,
};

enum class Scheme {
    Light,
    Dark,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Rgb {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    bool operator==(const x::design::Rgb& other) const = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* mode */
_nodiscard x::design::Mode parse_mode(std::string_view name); // "light", "dark", anything else: Auto
_nodiscard std::string_view mode_name(const x::design::Mode mode); // value of the settings: "system", "light", "dark"
_nodiscard inline x::design::Scheme resolve_scheme(const x::design::Mode mode, const bool system_dark) {return mode == x::design::Mode::Dark || (mode == x::design::Mode::Auto && system_dark) ? x::design::Scheme::Dark : x::design::Scheme::Light;};

/* color */
_nodiscard inline x::design::Rgb rgb(const std::uint32_t value) {return {static_cast<std::uint8_t>(value >> 16), static_cast<std::uint8_t>(value >> 8), static_cast<std::uint8_t>(value)};};
_nodiscard x::design::Rgb color(const x::design::Scheme scheme, const x::design::Color name);
_nodiscard inline std::string_view color_name(const x::design::Color name) {return x::design::color_names[static_cast<std::size_t>(name)];}; // ex: "accent-soft"
_nodiscard std::optional<x::design::Color> find_color(std::string_view name);
// 0..15: colors of the theme, 16..231: cube, 232..255: grays, another index: the foreground of a terminal
_nodiscard x::design::Rgb terminal_color(const x::design::Scheme scheme, const int index);

/* tools */
_nodiscard inline std::string hex(const x::design::Rgb value) {return std::format("#{:02x}{:02x}{:02x}", value.r, value.g, value.b);}; // "#rrggbb"
_nodiscard double contrast(const x::design::Rgb a, const x::design::Rgb b); // WCAG ratio, 1 .. 21

} // namespace end

#endif /* X_DESIGN_COLORS_H */
