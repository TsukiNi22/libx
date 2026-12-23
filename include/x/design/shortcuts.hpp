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
##  @file shortcuts.hpp

File Description:
##  Keyboard shortcuts every application shares (design/shortcuts.json)
\**************************************************************/

#ifndef X_DESIGN_SHORTCUTS_H
    #define X_DESIGN_SHORTCUTS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "x/design/tables.hpp"  // x::design::Shortcut, shortcuts (generated from design/*.json)
    #include <string_view>          // std::string_view
    #include <vector>               // std::vector

namespace x::design { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard const x::design::Shortcut* find_shortcut(std::string_view id); // nullptr: no such shortcut
_nodiscard std::vector<std::string_view> split_keys(std::string_view keys); // "q; Ctrl+Q" -> {"q", "Ctrl+Q"}

} // namespace end

#endif /* X_DESIGN_SHORTCUTS_H */
