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
##  @file random.hpp

File Description:
##  Random bytes and identifiers of the OpenSSL generator
\**************************************************************/

#ifndef X_SECURITY_RANDOM_H
    #define X_SECURITY_RANDOM_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _nodiscard
    #include "bytes.hpp"        // x::security::Bytes, to_hex
    #include <cstddef>          // std::size_t
    #include <string>           // std::string

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_hot _nodiscard x::security::Bytes random_bytes(const std::size_t size); // CSPRNG, throws Encryption

//----------------------------------------------------------------//
/* FUNCTION */
_nodiscard inline std::string random_id(const std::size_t bytes = 12) {return x::security::to_hex(x::security::random_bytes(bytes));}; // hexadecimal

} // namespace end

#endif /* X_SECURITY_RANDOM_H */
