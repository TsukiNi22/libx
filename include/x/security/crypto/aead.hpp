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
##  @file aead.hpp

File Description:
##  Authenticated encryption, AES-256-GCM
\**************************************************************/

#ifndef X_SECURITY_AEAD_H
    #define X_SECURITY_AEAD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _nodiscard
    #include "bytes.hpp"        // x::security::Bytes
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional

    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_AEAD_KEY_SIZE 32 // bytes
    #define X_AEAD_NONCE_SIZE 12 // bytes, never twice with the same key (only!)
    #define X_AEAD_TAG_SIZE 16 // bytes, after the cipher text

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_hot _nodiscard x::security::Bytes aead_seal(std::string_view key, std::string_view nonce, std::string_view aad, std::string_view plain); // throws Encryption
_hot _nodiscard std::optional<x::security::Bytes> aead_open(std::string_view key, std::string_view nonce, std::string_view aad, std::string_view sealed); // nullopt: forged or another key

} // namespace end

#endif /* X_SECURITY_AEAD_H */
