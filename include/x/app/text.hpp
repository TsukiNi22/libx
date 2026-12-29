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
    #include <vector>           // std::vector
    #include <span>             // std::span

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string lower(std::string_view text); // ASCII only, whatever the locale
_nodiscard std::string_view trim(std::string_view text); // ASCII blanks and line breaks removed at both ends
// Views of `text`. An empty text gives nothing, `empty` false: empty parts left out
_nodiscard std::vector<std::string_view> split(std::string_view text, const char separator, const bool empty = true);
_nodiscard std::string join(std::span<const std::string> parts, std::string_view separator);
_nodiscard std::string join(std::span<const std::string_view> parts, std::string_view separator);
// One word of a POSIX shell (ssh, a script), in single quotes when it needs them; not for cmd.exe nor a .desktop Exec key
_nodiscard std::string shell_quote(std::string_view word);
// A name Windows keeps for a device (CON, NUL, COM1...), with or without extension: what is written in it is lost
_nodiscard bool is_reserved_name(std::string_view name);

_nodiscard std::size_t utf8_length(const char first); // bytes of the character this one starts, 1 when it starts none
_hot _nodiscard char32_t decode_utf8(std::string_view text, std::size_t& pos); // pos < size, moved after; malformed: U+FFFD, 1 byte
_hot void encode_utf8(const char32_t ch, std::string& out); // appended; not a scalar value: U+FFFD
_nodiscard std::u32string to_utf32(std::string_view text);
_nodiscard std::string to_utf8(std::u32string_view text);
_nodiscard bool is_utf8(std::string_view text); // no stray byte, cut character, overlong form nor surrogate
// Views of `text` of `max` bytes at most, never cut inside a character; a character longer than `max` is a part of its own
_nodiscard std::vector<std::string_view> utf8_parts(std::string_view text, const std::size_t max);

} // namespace end

#endif /* X_APP_TEXT_H */
