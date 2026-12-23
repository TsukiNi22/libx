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
##  @file render.hpp

File Description:
##  Rows of a grid as escape sequences
\**************************************************************/

#ifndef X_TERM_RENDER_H
    #define X_TERM_RENDER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard, _hot
    #include "Grid.hpp"         // x::term::Grid, Style
    #include <string>           // std::string

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* ENUM */

// Colors a terminal shows
enum class Depth {
    None, // attributes only
    Ansi16,
    Ansi256,
    TrueColor,
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string sgr(const x::term::Style& style, const x::term::Depth depth); // "ESC [ 0 ; ... m": always a full state
_hot void append_row(const x::term::Grid& grid, const int y, const x::term::Depth depth, const bool unicode, std::string& out); // SGR and text, ended by a reset
_nodiscard std::string render_row(const x::term::Grid& grid, const int y, const x::term::Depth depth, const bool unicode = true);

} // namespace end

#endif /* X_TERM_RENDER_H */
