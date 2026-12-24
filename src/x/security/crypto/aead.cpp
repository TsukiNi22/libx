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
##  @file aead.cpp

File Description:
##  Authenticated encryption, AES-256-GCM
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/aead.hpp"
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <algorithm>
#include <climits>
#include <memory>
#include <array>

using CipherContext = std::unique_ptr<EVP_CIPHER_CTX, decltype(&::EVP_CIPHER_CTX_free)>;

// Sizes are int in OpenSSL
_nodiscard static bool usable(std::span<const std::byte> key, std::span<const std::byte> nonce, std::span<const std::byte> aad, const std::size_t data)
{
    return key.size() == X_AEAD_KEY_SIZE && nonce.size() == X_AEAD_NONCE_SIZE && aad.size() <= INT_MAX && data <= INT_MAX - X_AEAD_TAG_SIZE;
}

_nodiscard static const unsigned char* input(std::span<const std::byte> data)
{
    return reinterpret_cast<const unsigned char*>(data.data());
}

_nodiscard static unsigned char* output(std::span<std::byte> data)
{
    return reinterpret_cast<unsigned char*>(data.data());
}

_nodiscard static std::span<const std::byte> view(std::string_view data)
{
    return std::as_bytes(std::span(data));
}

//----------------------------------------------------------------//
/* FUNCTION */
/* into the bytes of the caller */
_hot void x::security::aead_seal(std::span<const std::byte> key, std::span<const std::byte> nonce, std::span<const std::byte> aad,
    std::span<const std::byte> plain, std::span<std::byte> sealed)
{
    if (!usable(key, nonce, aad, plain.size()) || sealed.size() != plain.size() + X_AEAD_TAG_SIZE) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "AES-256-GCM needs a 32 bytes key, a 12 bytes nonce and 16 bytes more for the sealed data");
    }

    const CipherContext context{::EVP_CIPHER_CTX_new(), &::EVP_CIPHER_CTX_free};
    unsigned char* out = output(sealed);
    unsigned char end[X_AEAD_TAG_SIZE] = {}; // GCM leaves nothing for the end
    int size = 0;

    if (!context
        || ::EVP_EncryptInit_ex(context.get(), ::EVP_aes_256_gcm(), nullptr, input(key), input(nonce)) != 1
        || (!aad.empty() && ::EVP_EncryptUpdate(context.get(), nullptr, &size, input(aad), static_cast<int>(aad.size())) != 1)
        || (!plain.empty() && ::EVP_EncryptUpdate(context.get(), out, &size, input(plain), static_cast<int>(plain.size())) != 1)
        || ::EVP_EncryptFinal_ex(context.get(), end, &size) != 1
        || ::EVP_CIPHER_CTX_ctrl(context.get(), EVP_CTRL_GCM_GET_TAG, X_AEAD_TAG_SIZE, out + plain.size()) != 1) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "AES-256-GCM encryption failed");
    }
}

_hot _nodiscard bool x::security::aead_open(std::span<const std::byte> key, std::span<const std::byte> nonce, std::span<const std::byte> aad,
    std::span<const std::byte> sealed, std::span<std::byte> plain)
{
    if (sealed.size() < X_AEAD_TAG_SIZE || plain.size() != sealed.size() - X_AEAD_TAG_SIZE || !usable(key, nonce, aad, plain.size())) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "AES-256-GCM needs a 32 bytes key, a 12 bytes nonce and 16 bytes less for the plain data");
    }

    const std::span<const std::byte> cipher = sealed.first(plain.size());
    const CipherContext context{::EVP_CIPHER_CTX_new(), &::EVP_CIPHER_CTX_free};
    std::array<std::byte, X_AEAD_TAG_SIZE> tag{}; // not const for OpenSSL
    unsigned char end[X_AEAD_TAG_SIZE] = {};
    int size = 0;

    std::ranges::copy(sealed.last(X_AEAD_TAG_SIZE), tag.begin());

    const bool opened = context
        && ::EVP_DecryptInit_ex(context.get(), ::EVP_aes_256_gcm(), nullptr, input(key), input(nonce)) == 1
        && (aad.empty() || ::EVP_DecryptUpdate(context.get(), nullptr, &size, input(aad), static_cast<int>(aad.size())) == 1)
        && (cipher.empty() || ::EVP_DecryptUpdate(context.get(), output(plain), &size, input(cipher), static_cast<int>(cipher.size())) == 1)
        && ::EVP_CIPHER_CTX_ctrl(context.get(), EVP_CTRL_GCM_SET_TAG, X_AEAD_TAG_SIZE, tag.data()) == 1
        && ::EVP_DecryptFinal_ex(context.get(), end, &size) == 1;

    // Nothing of a forged message is handed out
    if (!opened) ::OPENSSL_cleanse(plain.data(), plain.size());
    return opened;
}

/* into a new string */
_hot _nodiscard x::security::Bytes x::security::aead_seal(std::string_view key, std::string_view nonce, std::string_view aad, std::string_view plain)
{
    x::security::Bytes sealed(plain.size() + X_AEAD_TAG_SIZE, '\0');

    x::security::aead_seal(view(key), view(nonce), view(aad), view(plain), std::as_writable_bytes(std::span(sealed)));
    return sealed;
}

_hot _nodiscard std::optional<x::security::Bytes> x::security::aead_open(std::string_view key, std::string_view nonce, std::string_view aad, std::string_view sealed)
{
    // Wrong sizes come from the other side: refused like a forged message, not thrown
    if (sealed.size() < X_AEAD_TAG_SIZE || !usable(view(key), view(nonce), view(aad), sealed.size() - X_AEAD_TAG_SIZE)) return std::nullopt;

    x::security::Bytes plain(sealed.size() - X_AEAD_TAG_SIZE, '\0');

    if (!x::security::aead_open(view(key), view(nonce), view(aad), view(sealed), std::as_writable_bytes(std::span(plain)))) return std::nullopt;
    return plain;
}
