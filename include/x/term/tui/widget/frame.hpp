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
##  @file frame.hpp

File Description:
##  Frames, hints, tabs and messages
\**************************************************************/

#ifndef X_TERM_FRAME_H
    #define X_TERM_FRAME_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../../grid/Grid.hpp"      // x::term::Grid, Rect
    #include "../theme/Theme.hpp"       // x::term::Theme, Tone
    #include "Hits.hpp"                 // x::term::Hits
    #include <string_view>              // std::string_view
    #include <functional>               // std::function
    #include <cstddef>                  // std::size_t
    #include <string>                   // std::string
    #include <span>                     // std::span

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Border {
    Rounded,
    Square,
    Double,
    Ascii,
};

//----------------------------------------------------------------//
/* STRUCT */

// A key and what it does, ex: {"enter", "open"}
struct Hint {
    std::string key;
    std::string label;
    std::function<void(void)> action; // of a click, may be empty
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// A box with its title on the left of the top border and a note on the right; returns the inside, one column of margin
x::term::Rect draw_frame(x::term::Grid& grid, const x::term::Rect& area, std::string_view title, const x::term::Theme& theme, const x::term::Border border = x::term::Border::Rounded, std::string_view note = {});

// One row of key hints, those that do not fit left out
void draw_hints(x::term::Grid& grid, const x::term::Rect& row, std::span<const x::term::Hint> hints, const x::term::Theme& theme, x::term::Hits* hits = nullptr);

// One row of tabs, the active one marked; a click selects
void draw_tabs(x::term::Grid& grid, const x::term::Rect& row, std::span<const std::string> names, const std::size_t active, const x::term::Theme& theme, x::term::Hits* hits = nullptr, const std::function<void(std::size_t)>& select = {});

// A text wrapped in the area, in the color of its tone, with the icon of the tone on the first line; returns the rows used
int draw_message(x::term::Grid& grid, const x::term::Rect& area, std::string_view text, const x::term::Tone tone, const x::term::Theme& theme);

} // namespace end

#endif /* X_TERM_FRAME_H */
