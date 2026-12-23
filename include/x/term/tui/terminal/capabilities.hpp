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
##  @file capabilities.hpp

File Description:
##  What a terminal can draw and report
\**************************************************************/

#ifndef X_TERM_CAPABILITIES_H
    #define X_TERM_CAPABILITIES_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../../grid/render.hpp"    // x::term::Depth
    #include <x/app/environment.hpp>    // x::app::Environment
    #include <string_view>              // std::string_view
    #include <optional>                 // std::optional
    #include <string>                   // std::string

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// What a terminal can show
struct Capabilities {
    bool ansi = true; // cursor moves and the alternate screen
    x::term::Depth depth = x::term::Depth::TrueColor;
    bool unicode = true; // box drawing, blocks and arrows
    bool mouse = true; // SGR mouse reports

    bool operator==(const Capabilities& other) const = default;
};

//----------------------------------------------------------------//
/* TYPEDEF */
using Environment = x::app::Environment;

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * From TERM, COLORTERM, TERM_PROGRAM, NO_COLOR and the locale. Words of `overrides`, separated by spaces or commas:
 * ascii, unicode, mono, 16, 256, truecolor, mouse, no-mouse, ansi
*/
_nodiscard x::term::Capabilities parse_capabilities(const x::term::Environment& environment, std::string_view overrides, const bool windows);
_nodiscard x::term::Capabilities detect_capabilities(std::string_view override_variable = {}); // of this process, ex: "XDESK_TTY"

} // namespace end

#endif /* X_TERM_CAPABILITIES_H */
