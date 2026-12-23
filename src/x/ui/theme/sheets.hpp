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
##  @file sheets.hpp

File Description:
##  Parts of the style sheet and its glyph images
\**************************************************************/

#ifndef X_UI_SHEETS_H
    #define X_UI_SHEETS_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "x/design/colors.hpp"  // x::design::Scheme
    #include <QString>              // QString

// Internal: the style sheet is written with "@token", see expand_style
namespace x::ui::sheets { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard QString base(void); // windows, cards, texts, buttons
_nodiscard QString inputs(void); // fields, combo boxes, check boxes, sliders
_nodiscard QString views(void); // tables, tabs, toolbars, menus, scroll bars

// PNG file of a glyph ("check", "down", "up" and "-off"), drawn once by scheme. Empty: no such glyph
_nodiscard QString glyph_file(const QString& glyph, const x::design::Scheme scheme);

} // namespace end

#endif /* X_UI_SHEETS_H */
