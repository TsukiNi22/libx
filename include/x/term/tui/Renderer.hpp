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
##  @file Renderer.hpp

File Description:
##  Frames drawn on a terminal, only what changed
\**************************************************************/

#ifndef X_TERM_RENDERER_H
    #define X_TERM_RENDERER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _hot
    #include "terminal/capabilities.hpp"    // x::term::Capabilities
    #include "terminal/ITerminal.hpp"       // x::term::ITerminal
    #include "../grid/Grid.hpp"             // x::term::Grid, Point, Size
    #include <optional>                     // std::optional
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// Frames on a terminal: only the rows that changed are written again, in one synchronized update
class Renderer {
    private:
        x::term::ITerminal& _terminal;
        x::term::Capabilities _capabilities;
        std::vector<std::string> _shown; // rows on the screen
        x::term::Size _size{0, 0};
        std::optional<x::term::Point> _cursor;

    public:
        // ---------- Pre-Function -------- //
        _hot void present(const x::term::Grid& frame, const std::optional<x::term::Point> cursor = std::nullopt); // nullopt: cursor hidden

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const x::term::Capabilities& capabilities(void) const {return this->_capabilities;};
        void invalidate(void)                                                   {this->_shown.clear();}; // the next frame is written whole

        // ---------- Constructor --------- //
        Renderer(x::term::ITerminal& terminal, const x::term::Capabilities& capabilities): _terminal{terminal}, _capabilities{capabilities} { /* Nothing */ };
};

} // namespace end

#endif /* X_TERM_RENDERER_H */
