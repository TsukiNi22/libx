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
##  @file Color.hpp

File Description:
##  Colors of a terminal cell and their conversions
\**************************************************************/

#ifndef X_TERM_COLOR_H
    #define X_TERM_COLOR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>     // _nodiscard
    #include "x/design/colors.hpp" // x::design::Scheme
    #include <string_view>         // std::string_view
    #include <optional>            // std::optional
    #include <cstdint>             // std::uint8_t, std::uint32_t

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class ColorKind: std::uint8_t {
    Default, // the one of the terminal
    Indexed, // 0-255 of xterm
    Rgb,
};

//----------------------------------------------------------------//
/* CLASS */

// A color of a cell: the default one, one of the 256 of xterm (a theme may redefine them) or an exact RGB
class Color {
    private:
        std::uint32_t _value = 0; // kind in the high byte, then the index or 0xRRGGBB

        // ---------- Constructor --------- //
        constexpr explicit Color(const std::uint32_t value): _value{value} { /* Nothing */ };

    public:
        // ------------ Function ---------- //
        /* setup */
        _nodiscard static constexpr Color indexed(const std::uint8_t index) {return Color{(static_cast<std::uint32_t>(x::term::ColorKind::Indexed) << 24) | index};};
        _nodiscard static constexpr Color rgb(const std::uint32_t rgb)      {return Color{(static_cast<std::uint32_t>(x::term::ColorKind::Rgb) << 24) | (rgb & 0xFFFFFF)};};

        /* getter */
        _nodiscard constexpr x::term::ColorKind kind(void) const {return static_cast<x::term::ColorKind>(this->_value >> 24);};
        _nodiscard constexpr bool isDefault(void) const          {return this->_value == 0;};
        _nodiscard constexpr std::uint32_t value(void) const     {return this->_value & 0xFFFFFF;}; // index or 0xRRGGBB

        // ------------ Operator ---------- //
        constexpr bool operator==(const Color& other) const = default;

        // ---------- Constructor --------- //
        constexpr Color() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::uint32_t palette_color(const std::uint8_t index, const x::design::Scheme scheme = x::design::Scheme::Dark); // 0xRRGGBB, 0-15 from design/
_nodiscard std::uint32_t to_rgb(const x::term::Color color, const std::uint32_t fallback); // fallback: the default color
_nodiscard std::uint8_t nearest_256(const std::uint32_t rgb);
_nodiscard std::uint8_t nearest_16(const std::uint32_t rgb);
_nodiscard std::uint32_t blend(const std::uint32_t from, const std::uint32_t to, const double ratio); // ratio of `to`, 0-1
_nodiscard std::optional<std::uint32_t> parse_hex(std::string_view text); // "#rrggbb"

} // namespace end

#endif /* X_TERM_COLOR_H */
