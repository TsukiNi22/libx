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
##  @file hash.hpp

File Description:
##  Digests, message authentication codes and password derivation
\**************************************************************/

#ifndef X_SECURITY_HASH_H
    #define X_SECURITY_HASH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _cold, _nodiscard
    #include "bytes.hpp"        // x::security::Bytes
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <cstdint>          // std::uint32_t
    #include <cstddef>          // std::size_t
    #include <memory>           // std::unique_ptr
    #include <span>             // std::span

struct evp_md_ctx_st; // the digest of OpenSSL, its headers stay out of this one

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// The default is the cost of the pairing codes: both sides must use the same
struct Argon2Cost {
    std::uint32_t memory = 65536; // KiB
    std::uint32_t iterations = 3;
    std::uint32_t lanes = 1;
};

//----------------------------------------------------------------//
/* CLASS */

// SHA-256 of data coming piece by piece (download, upload): digest() does not end it, update() may go on
class Sha256 {
    private:
        std::unique_ptr<evp_md_ctx_st, void (*)(evp_md_ctx_st*)> _context;

    public:
        // ---------- Pre-Function -------- //
        _hot void update(std::string_view data); // throws Encryption
        _nodiscard x::security::Bytes digest(void) const; // of everything given so far, throws Encryption

        // ---------- Constructor --------- //
        Sha256(void); // throws Encryption
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* digests */
_cold _nodiscard x::security::Bytes sha1(std::string_view data); // websocket handshake (only!)
_hot _nodiscard x::security::Bytes sha256(std::string_view data);
_cold _nodiscard x::security::Bytes sha256_file(const std::filesystem::path& file); // read piece by piece, throws Read
_hot _nodiscard x::security::Bytes hmac_sha256(std::string_view key, std::string_view message);

/* comparison */
_hot _nodiscard bool constant_equal(std::string_view a, std::string_view b); // timing safe, an empty secret never matches

/* derivation */
_cold _nodiscard x::security::Bytes argon2id(std::string_view password, std::string_view salt, const x::security::Argon2Cost& cost = {}, const std::size_t length = 32); // throws Encryption
_cold _nodiscard bool argon2id_available(void); // OpenSSL >= 3.2

/* into the bytes of the caller */
_hot void sha256(std::span<const std::byte> data, std::span<std::byte, 32> out); // throws Encryption
_hot void hmac_sha256(std::span<const std::byte> key, std::span<const std::byte> message, std::span<std::byte, 32> out);
_cold void argon2id(std::span<const std::byte> password, std::span<const std::byte> salt, std::span<std::byte> out,
    const x::security::Argon2Cost& cost = {}); // the length is that of `out`, throws Encryption

} // namespace end

#endif /* X_SECURITY_HASH_H */
