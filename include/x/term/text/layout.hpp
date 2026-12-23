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
##  @file layout.hpp

File Description:
##  Text cut, padded and wrapped to a width
\**************************************************************/

#ifndef X_TERM_LAYOUT_H
    #define X_TERM_LAYOUT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard int text_width(std::string_view text); // cells
_nodiscard std::string fit_text(std::string_view text, const int max); // cut to max cells, the last one "…" when cut
_nodiscard std::string pad_text(std::string_view text, const int max, const bool right = false); // exactly max cells; right: aligned to the right
_nodiscard std::vector<std::string> wrap_text(std::string_view text, const int max); // at spaces, a long word cut, "\n" kept

} // namespace end

#endif /* X_TERM_LAYOUT_H */
