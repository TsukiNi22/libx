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
##  @file Grid.hpp

File Description:
##  Grid of cells: text, areas and scrolling
\**************************************************************/

#ifndef X_TERM_GRID_H
    #define X_TERM_GRID_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard, _hot
    #include "Cell.hpp"         // x::term::Cell, Style, Size, Rect
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <string>           // std::string
    #include <vector>           // std::vector
    #include <span>             // std::span

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// cols x rows cells, shared by the screen of a terminal and the frames of a terminal interface. Writes are clipped
class Grid {
    private:
        x::term::Size _size{0, 0};
        std::vector<x::term::Cell> _cells;

        // ---------- Pre-Function -------- //
        void repair_(const int y); // no half of a wide character left alone

        // ------------ Function ---------- //
        _nodiscard inline std::size_t index_(const int x, const int y) const {return static_cast<std::size_t>(y) * static_cast<std::size_t>(this->_size.cols) + static_cast<std::size_t>(x);};
        _nodiscard inline bool inside_(const int x, const int y) const       {return x >= 0 && y >= 0 && x < this->_size.cols && y < this->_size.rows;};

    public:
        // ---------- Pre-Function -------- //
        /* setup */
        void resize(const x::term::Size size); // content kept: cut or extended with blanks
        void clear(const x::term::Style& style = {});

        /* writes */
        _hot void put(const int x, const int y, const char32_t ch, const x::term::Style& style); // wide: 2 cells, combining: joins the cell before x
        _hot int text(const int x, const int y, std::string_view utf8, const x::term::Style& style, const int max = -1); // returns the column after the text
        void fill(const x::term::Rect& area, const x::term::Style& style, const char32_t ch = U' ');
        void restyle(const x::term::Rect& area, const x::term::Style& style); // characters kept

        /* lines and cells moved */
        void scroll(const int top, const int bottom, const int count, const x::term::Style& blank); // rows top..bottom moved up (count < 0: down)
        void insert(const int x, const int y, const int count, const x::term::Style& blank); // blanks at x, the end of the row lost
        void erase(const int x, const int y, const int count, const x::term::Style& blank); // cells removed at x, blanks at the end of the row

        /* output */
        _nodiscard std::string line(const int y) const; // the characters of a row, trailing spaces cut
        _nodiscard std::string plain(void) const; // every row, ended by "\n"

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline x::term::Size size(void) const                               {return this->_size;};
        _hot _nodiscard inline const x::term::Cell& at(const int x, const int y) const {static const x::term::Cell blank; return this->inside_(x, y) ? this->_cells[this->index_(x, y)] : blank;};
        _hot _nodiscard inline std::span<const x::term::Cell> row(const int y) const   {return this->inside_(0, y) ? std::span<const x::term::Cell>(this->_cells).subspan(this->index_(0, y), static_cast<std::size_t>(this->_size.cols)) : std::span<const x::term::Cell>{};};

        // ---------- Constructor --------- //
        Grid() = default;
        explicit Grid(const x::term::Size size) {this->resize(size);};
};

} // namespace end

#endif /* X_TERM_GRID_H */
