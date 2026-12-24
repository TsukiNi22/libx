/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file filter.hpp

File Description:
##  What a read of the accessibility keeps, and what is never read
\**************************************************************/

#ifndef X_DESKTOP_ACCESSIBILITY_FILTER_H
    #define X_DESKTOP_ACCESSIBILITY_FILTER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                            // _nodiscard
    #include "x/desktop/accessibility/IAccessibility.hpp" // x::desktop::Element, x::desktop::ReadOptions
    #include <string_view>                                // std::string_view

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
/* filters of ReadOptions */
_nodiscard bool is_interactive_role(std::string_view role);
_nodiscard bool holds_words(std::string_view text, std::string_view words); // any case (ASCII and Latin-1 letters)
_nodiscard bool element_wanted(const x::desktop::Element& element, const x::desktop::ReadOptions& options); // interactive and words

/* secrets: a field that may be one is taken as one */
_nodiscard bool is_secret_name(std::string_view name); // the label of a password field, even shown in clear
_nodiscard bool is_masked_value(std::string_view value); // bullets or stars only

} // namespace end

#endif /* X_DESKTOP_ACCESSIBILITY_FILTER_H */
