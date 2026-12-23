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
##  Text shared by the sections: ASCII case and UTF-8
\**************************************************************/

#ifndef X_APP_TEXT_H
    #define X_APP_TEXT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard, _hot
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <string>           // std::string

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string lower(std::string_view text); // ASCII only, whatever the locale

_nodiscard std::size_t utf8_length(const char first); // bytes of the character this one starts, 1 when it starts none
_hot _nodiscard char32_t decode_utf8(std::string_view text, std::size_t& pos); // pos < size, moved after; malformed: U+FFFD, 1 byte
_hot void encode_utf8(const char32_t ch, std::string& out); // appended; not a scalar value: U+FFFD
_nodiscard std::u32string to_utf32(std::string_view text);
_nodiscard std::string to_utf8(std::u32string_view text);

} // namespace end

#endif /* X_APP_TEXT_H */
