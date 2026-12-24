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
##  @file code.hpp

File Description:
##  Text of the pairing codes: Crockford base32, grouped by 3
\**************************************************************/

#ifndef X_SECURITY_CODE_H
    #define X_SECURITY_CODE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _nodiscard
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <string>           // std::string

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold _nodiscard std::string random_code(const std::size_t length); // without I L O U, grouped: "K7F-29Q-XM4"
_cold _nodiscard std::string random_digits(const std::size_t length); // uniform, grouped: "482-913", for Pake.hpp only
_cold _nodiscard std::string normalize_code(std::string_view code); // upper case, separators removed, O -> 0, I / L -> 1
_cold _nodiscard std::string group_code(std::string_view code); // "K7F29QXM4" -> "K7F-29Q-XM4"

} // namespace end

#endif /* X_SECURITY_CODE_H */
