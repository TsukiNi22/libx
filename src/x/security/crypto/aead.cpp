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
#include <openssl/evp.h>
#include <climits>
#include <memory>

using CipherContext = std::unique_ptr<EVP_CIPHER_CTX, decltype(&::EVP_CIPHER_CTX_free)>;

// Sizes are int in OpenSSL
_nodiscard static bool usable(std::string_view key, std::string_view nonce, std::string_view aad, std::string_view data)
{
    return key.size() == X_AEAD_KEY_SIZE && nonce.size() == X_AEAD_NONCE_SIZE && aad.size() <= INT_MAX && data.size() <= INT_MAX - X_AEAD_TAG_SIZE;
}

_nodiscard static const unsigned char* bytes(std::string_view data)
{
    return reinterpret_cast<const unsigned char*>(data.data());
}

_hot _nodiscard x::security::Bytes x::security::aead_seal(std::string_view key, std::string_view nonce, std::string_view aad, std::string_view plain)
{
    if (!usable(key, nonce, aad, plain)) _unlikely {throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "AES-256-GCM needs a 32 bytes key and a 12 bytes nonce");}

    const CipherContext context{::EVP_CIPHER_CTX_new(), &::EVP_CIPHER_CTX_free};
    x::security::Bytes sealed(plain.size() + X_AEAD_TAG_SIZE, '\0');
    unsigned char* out = reinterpret_cast<unsigned char*>(sealed.data());
    int size = 0;
    int last = 0;

    if (!context
        || ::EVP_EncryptInit_ex(context.get(), ::EVP_aes_256_gcm(), nullptr, bytes(key), bytes(nonce)) != 1
        || (!aad.empty() && ::EVP_EncryptUpdate(context.get(), nullptr, &size, bytes(aad), static_cast<int>(aad.size())) != 1)
        || ::EVP_EncryptUpdate(context.get(), out, &size, bytes(plain), static_cast<int>(plain.size())) != 1
        || ::EVP_EncryptFinal_ex(context.get(), out + size, &last) != 1
        || ::EVP_CIPHER_CTX_ctrl(context.get(), EVP_CTRL_GCM_GET_TAG, X_AEAD_TAG_SIZE, out + plain.size()) != 1) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "AES-256-GCM encryption failed");
    }
    return sealed;
}

_hot _nodiscard std::optional<x::security::Bytes> x::security::aead_open(std::string_view key, std::string_view nonce, std::string_view aad, std::string_view sealed)
{
    if (sealed.size() < X_AEAD_TAG_SIZE || !usable(key, nonce, aad, sealed.substr(X_AEAD_TAG_SIZE))) return std::nullopt;

    const std::string_view cipher = sealed.substr(0, sealed.size() - X_AEAD_TAG_SIZE);
    std::string tag(sealed.substr(cipher.size())); // not const for OpenSSL
    const CipherContext context{::EVP_CIPHER_CTX_new(), &::EVP_CIPHER_CTX_free};
    x::security::Bytes plain(cipher.size(), '\0');
    unsigned char* out = reinterpret_cast<unsigned char*>(plain.data());
    int size = 0;
    int last = 0;

    if (!context
        || ::EVP_DecryptInit_ex(context.get(), ::EVP_aes_256_gcm(), nullptr, bytes(key), bytes(nonce)) != 1
        || (!aad.empty() && ::EVP_DecryptUpdate(context.get(), nullptr, &size, bytes(aad), static_cast<int>(aad.size())) != 1)
        || ::EVP_DecryptUpdate(context.get(), out, &size, bytes(cipher), static_cast<int>(cipher.size())) != 1
        || ::EVP_CIPHER_CTX_ctrl(context.get(), EVP_CTRL_GCM_SET_TAG, X_AEAD_TAG_SIZE, tag.data()) != 1
        || ::EVP_DecryptFinal_ex(context.get(), out + size, &last) != 1) {
        return std::nullopt;
    }
    return plain;
}
