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
##  @file unicode.hpp

File Description:
##  UTF-8 and width of the characters
\**************************************************************/

#ifndef X_TERM_UNICODE_H
    #define X_TERM_UNICODE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard, _hot
    #include <x/app/text.hpp>   // x::app::decode_utf8, encode_utf8...
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <string>           // std::string

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
// the UTF-8 of x::app, under the names of the terminal
using x::app::decode_utf8;
using x::app::encode_utf8;
using x::app::to_utf32;
using x::app::to_utf8;
using x::app::utf8_length;

//----------------------------------------------------------------//
/* PROTOTYPE */
_hot _nodiscard int char_width(const char32_t ch); // cells: 0 (control, combining), 1, 2 (East Asian wide, emoji)
_nodiscard char ascii_of(const char32_t ch); // look-alike for a terminal without unicode, '?' when none

} // namespace end

#endif /* X_TERM_UNICODE_H */
