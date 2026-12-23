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
##  @file List.hpp

File Description:
##  Scrollable list with a selection
\**************************************************************/

#ifndef X_TERM_LIST_H
    #define X_TERM_LIST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../../grid/Grid.hpp"      // x::term::Grid, Rect
    #include "../theme/Theme.hpp"       // x::term::Theme, Tone
    #include "../input/Key.hpp"         // x::term::Event
    #include <functional>               // std::function
    #include <algorithm>                // std::ranges
    #include <cstddef>                  // std::size_t
    #include <string>                   // std::string

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// What a list shows of one item
struct ListRow {
    std::string left;
    std::string right; // aligned to the right
    x::term::Tone tone = x::term::Tone::Normal;
};

//----------------------------------------------------------------//
/* CLASS */

// Selection and scroll of a list of any size: only the visible items are asked and drawn
class List {
    private:
        std::size_t _count = 0;
        std::size_t _selected = 0;
        std::size_t _top = 0; // first item shown
        x::term::Rect _area; // of the last draw

    public:
        // ---------- Pre-Function -------- //
        void resize(const std::size_t count); // items of the list, the selection kept inside
        void move(const long long delta); // clamped to the ends
        bool handle(const x::term::Event& event); // arrows, page, home, end, wheel, click on a row; false: not for the list
        void draw(x::term::Grid& grid, const x::term::Rect& area, const std::function<x::term::ListRow(std::size_t)>& row, const x::term::Theme& theme);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::size_t count(void) const    {return this->_count;};
        _nodiscard inline std::size_t selected(void) const {return this->_selected;}; // 0 when empty
        _nodiscard inline std::size_t top(void) const      {return this->_top;};
        void select(const std::size_t index)               {this->_selected = this->_count == 0 ? 0 : std::min(index, this->_count - 1);};
};

} // namespace end

#endif /* X_TERM_LIST_H */
