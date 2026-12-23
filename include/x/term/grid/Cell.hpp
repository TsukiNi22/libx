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
##  @file Cell.hpp

File Description:
##  Cell of a terminal screen, its style and the geometry
\**************************************************************/

#ifndef X_TERM_CELL_H
    #define X_TERM_CELL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard, _hot
    #include "Color.hpp"        // x::term::Color
    #include <cstdint>          // std::uint8_t
    #include <string>           // std::string
    #include <array>            // std::array

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* ENUM */

// Bits of Style::attributes
enum class Attribute: std::uint8_t {
    Bold      = 1 << 0,
    Dim       = 1 << 1,
    Italic    = 1 << 2,
    Underline = 1 << 3,
    Blink     = 1 << 4,
    Inverse   = 1 << 5,
    Hidden    = 1 << 6,
    Strike    = 1 << 7,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Size {
    int cols = 80;
    int rows = 24;

    bool operator==(const Size& other) const = default;
};

struct Point {
    int x = 0; // column, 0 based
    int y = 0; // row, 0 based

    bool operator==(const Point& other) const = default;
};

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    _nodiscard inline bool contains(const x::term::Point at) const {return at.x >= this->x && at.y >= this->y && at.x < this->x + this->w && at.y < this->y + this->h;};
    _nodiscard inline bool empty(void) const                       {return this->w <= 0 || this->h <= 0;};
    bool operator==(const Rect& other) const = default;
};

struct Style {
    x::term::Color fg;
    x::term::Color bg;
    std::uint8_t attributes = 0; // bits of x::term::Attribute

    _nodiscard inline bool has(const x::term::Attribute attribute) const    {return (this->attributes & static_cast<std::uint8_t>(attribute)) != 0;};
    _nodiscard inline Style with(const x::term::Attribute attribute) const  {return {this->fg, this->bg, static_cast<std::uint8_t>(this->attributes | static_cast<std::uint8_t>(attribute))};};
    inline void set(const x::term::Attribute attribute, const bool enabled) {this->attributes = static_cast<std::uint8_t>(enabled ? this->attributes | static_cast<std::uint8_t>(attribute) : this->attributes & ~static_cast<std::uint8_t>(attribute));};
    bool operator==(const Style& other) const = default;
};

// One cell of a screen: a character and the combining ones joined to it
struct Cell {
    char32_t ch = U' '; // 0: right half of the wide character before
    std::array<char32_t, 2> marks{}; // combining characters, 0: none
    x::term::Style style;

    bool operator==(const Cell& other) const = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_hot void append_cell(const x::term::Cell& cell, std::string& out); // UTF-8 of the cell, nothing for a right half

} // namespace end

#endif /* X_TERM_CELL_H */
