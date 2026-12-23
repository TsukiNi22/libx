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
##  @file version.hpp

File Description:
##  Versions of the applications: read and compared
\**************************************************************/

#ifndef X_SUITE_STATUS_VERSION_H
    #define X_SUITE_STATUS_VERSION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <compare>          // std::strong_ordering
    #include <string>           // std::string

namespace x::suite { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// The first "x.y[.z][-suffix]" of a text, without its "v": "xmouse 1.0.17 (...)" -> "1.0.17"
_nodiscard std::optional<std::string> find_version(std::string_view text);

// Number by number, a missing one is 0; "-pre" (any word) is before the release, "-3" (a build) after it
_nodiscard std::strong_ordering compare_versions(std::string_view a, std::string_view b);

} // namespace end

#endif /* X_SUITE_STATUS_VERSION_H */
