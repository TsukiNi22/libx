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
##  @file text.hpp

File Description:
##  Checks of the words read from a manifest or a release
\**************************************************************/

#ifndef X_SUITE_TEXT_H
    #define X_SUITE_TEXT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <algorithm>        // std::ranges::all_of

// Internal
namespace x::suite { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Not empty, no control character, bounded
_nodiscard inline bool is_line(std::string_view value)
{
    if (value.empty() || value.size() > 300) return false;
    return std::ranges::all_of(value, [](const char c) {return static_cast<unsigned char>(c) >= ' ' && c != 127;});
}

// A name inside a folder: no separator, no drive, never "." / ".." or an option
_nodiscard inline bool is_file_name(std::string_view value)
{
    return x::suite::is_line(value) && !value.starts_with('.') && !value.starts_with('-') && value.find_first_of("/\\:") == std::string_view::npos;
}

} // namespace end

#endif /* X_SUITE_TEXT_H */
