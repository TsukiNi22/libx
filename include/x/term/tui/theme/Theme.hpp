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
##  @file Theme.hpp

File Description:
##  Colors of a terminal interface
\**************************************************************/

#ifndef X_TERM_THEME_H
    #define X_TERM_THEME_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../terminal/capabilities.hpp" // x::term::Capabilities
    #include "../../grid/Cell.hpp"          // x::term::Color, Style
    #include <x/app/settings/access.hpp>    // x::app::Value
    #include <x/design/tone.hpp>            // x::design::Tone

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Tone = x::design::Tone; // intent of a text: its color

//----------------------------------------------------------------//
/* STRUCT */

// The colors of the xsuite design, same names in every interface (design/colors.json): dim is "line", info the blue of its terminals
struct Theme {
    x::term::Color bg;
    x::term::Color surface;
    x::term::Color text;
    x::term::Color muted;
    x::term::Color dim;
    x::term::Color border;
    x::term::Color accent;
    x::term::Color accent_soft;
    x::term::Color accent_text; // on a plate of the accent
    x::term::Color ok;
    x::term::Color warn;
    x::term::Color danger;
    x::term::Color info;
    bool mono = false; // no color shown: a selection is inverted

    _nodiscard x::term::Color tone(const x::term::Tone tone) const;
    _nodiscard x::term::Style style(const x::term::Tone tone = x::term::Tone::Normal) const; // on bg
    _nodiscard x::term::Style selected(void) const; // the chosen row of a list, the active tab
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard x::term::Theme dark_theme(void); // the schemes of design/colors.json
_nodiscard x::term::Theme light_theme(void);

/*
 * The base theme with the colors of an object: names of Theme (or with '-' for '_') -> "#rrggbb" or "default".
 * Other names are left to the other interfaces. Throws Parser on a wrong color
*/
_nodiscard x::term::Theme load_theme(const x::app::Value& colors, x::term::Theme base);
// The theme as the terminal can show it: without colors, mono (selections are inverted)
_nodiscard x::term::Theme fit_theme(x::term::Theme theme, const x::term::Capabilities& capabilities);

} // namespace end

#endif /* X_TERM_THEME_H */
