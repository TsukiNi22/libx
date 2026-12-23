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
##  @file bytes.hpp

File Description:
##  Raw bytes, their hexadecimal and base64 texts
\**************************************************************/

#ifndef X_SECURITY_BYTES_H
    #define X_SECURITY_BYTES_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <string>           // std::string

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Bytes = std::string; // raw bytes, not a text

//----------------------------------------------------------------//
/* PROTOTYPE */
/* hexadecimal */
_nodiscard std::string to_hex(std::string_view data); // lower case
_nodiscard std::optional<x::security::Bytes> from_hex(std::string_view text); // nullopt: not hexadecimal

/* base64: standard alphabet, with padding */
_nodiscard std::string to_base64(std::string_view data);
_nodiscard std::optional<x::security::Bytes> from_base64(std::string_view text); // nullopt: not base64

/* secrets */
void wipe(std::string& secret) noexcept; // overwritten, then emptied

} // namespace end

#endif /* X_SECURITY_BYTES_H */
