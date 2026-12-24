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
    #include <cstddef>          // std::byte
    #include <span>             // std::span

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
/*
 * The same with the bytes of the caller: no copy of a secret is left behind (x::app::Secret). `sealed` is
 * X_AEAD_TAG_SIZE longer than `plain`. Throws InvalidArgument: a size is wrong
*/
_hot void aead_seal(std::span<const std::byte> key, std::span<const std::byte> nonce, std::span<const std::byte> aad,
    std::span<const std::byte> plain, std::span<std::byte> sealed); // throws Encryption
_hot _nodiscard bool aead_open(std::span<const std::byte> key, std::span<const std::byte> nonce, std::span<const std::byte> aad,
    std::span<const std::byte> sealed, std::span<std::byte> plain); // false: forged or another key, `plain` is zeros

} // namespace end

#endif /* X_SECURITY_AEAD_H */
