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
##  @file hash.cpp

File Description:
##  Digests, message authentication codes and password derivation
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/hash.hpp"
#include <openssl/crypto.h>
#include <openssl/params.h>
#include <openssl/hmac.h>
#include <openssl/evp.h>
#include <openssl/kdf.h>
#include <openssl/sha.h>
#include <fstream>
#include <climits>
#include <vector>
#include <memory>

// Never null: some calls of OpenSSL refuse a null pointer even for no byte
_nodiscard static const unsigned char* input(std::span<const std::byte> data)
{
    static constexpr unsigned char nothing = 0;

    return data.empty() ? &nothing : reinterpret_cast<const unsigned char*>(data.data());
}

_nodiscard static std::span<const std::byte> view(std::string_view data)
{
    return std::as_bytes(std::span(data));
}

_cold _nodiscard x::security::Bytes x::security::sha1(std::string_view data)
{
    x::security::Bytes digest(SHA_DIGEST_LENGTH, '\0');

    ::SHA1(reinterpret_cast<const unsigned char*>(data.data()), data.size(), reinterpret_cast<unsigned char*>(digest.data()));
    return digest;
}

_hot _nodiscard x::security::Bytes x::security::sha256(std::string_view data)
{
    x::security::Bytes digest(SHA256_DIGEST_LENGTH, '\0');

    x::security::sha256(view(data), std::as_writable_bytes(std::span(digest)).first<SHA256_DIGEST_LENGTH>());
    return digest;
}

_hot void x::security::sha256(std::span<const std::byte> data, std::span<std::byte, 32> out)
{
    if (!::SHA256(input(data), data.size(), reinterpret_cast<unsigned char*>(out.data()))) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "SHA256 failed");
    }
}

_hot void x::security::Sha256::update(std::string_view data)
{
    // Null once moved from
    if (!this->_context || ::EVP_DigestUpdate(this->_context.get(), data.data(), data.size()) != 1) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "SHA256 failed");
    }
}

_nodiscard x::security::Bytes x::security::Sha256::digest(void) const
{
    const std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> copy(::EVP_MD_CTX_new(), &EVP_MD_CTX_free);
    x::security::Bytes digest(SHA256_DIGEST_LENGTH, '\0');

    // A final ends the context: the one kept goes on
    if (!this->_context || !copy || ::EVP_MD_CTX_copy_ex(copy.get(), this->_context.get()) != 1
        || ::EVP_DigestFinal_ex(copy.get(), reinterpret_cast<unsigned char*>(digest.data()), nullptr) != 1) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "SHA256 failed");
    }
    return digest;
}

x::security::Sha256::Sha256(void)
: _context{::EVP_MD_CTX_new(), &EVP_MD_CTX_free}
{
    if (!this->_context || ::EVP_DigestInit_ex(this->_context.get(), ::EVP_sha256(), nullptr) != 1) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "SHA256 failed");
    }
}

_cold _nodiscard x::security::Bytes x::security::sha256_file(const std::filesystem::path& file)
{
    x::security::Sha256 hash;
    std::ifstream stream(file, std::ios::binary);
    std::vector<char> piece(64 * 1024);

    while (stream) {
        stream.read(piece.data(), static_cast<std::streamsize>(piece.size()));
        hash.update({piece.data(), static_cast<std::size_t>(stream.gcount())});
    }
    // The end of the file sets eof, anything else stopped the reading before it
    if (!stream.eof()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "cannot read " + file.string());
    return hash.digest();
}

_hot _nodiscard x::security::Bytes x::security::hmac_sha256(std::string_view key, std::string_view message)
{
    x::security::Bytes mac(SHA256_DIGEST_LENGTH, '\0');

    x::security::hmac_sha256(view(key), view(message), std::as_writable_bytes(std::span(mac)).first<SHA256_DIGEST_LENGTH>());
    return mac;
}

_hot void x::security::hmac_sha256(std::span<const std::byte> key, std::span<const std::byte> message, std::span<std::byte, 32> out)
{
    unsigned int size = 0;

    if (key.size() > INT_MAX || !::HMAC(::EVP_sha256(), input(key), static_cast<int>(key.size()), input(message), message.size(), reinterpret_cast<unsigned char*>(out.data()), &size)) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "HMAC-SHA256 failed");
    }
}

_hot _nodiscard bool x::security::constant_equal(std::string_view a, std::string_view b)
{
    if (a.size() != b.size() || a.empty()) return false;
    return ::CRYPTO_memcmp(a.data(), b.data(), a.size()) == 0;
}

_nodiscard static std::unique_ptr<EVP_KDF, decltype(&::EVP_KDF_free)> argon2_kdf(void)
{
    return {::EVP_KDF_fetch(nullptr, "ARGON2ID", nullptr), &::EVP_KDF_free};
}

_cold _nodiscard x::security::Bytes x::security::argon2id(std::string_view password, std::string_view salt, const x::security::Argon2Cost& cost, const std::size_t length)
{
    x::security::Bytes key(length, '\0');

    x::security::argon2id(view(password), view(salt), std::as_writable_bytes(std::span(key)), cost);
    return key;
}

_cold void x::security::argon2id(std::span<const std::byte> password, std::span<const std::byte> salt, std::span<std::byte> out,
    const x::security::Argon2Cost& cost)
{
    const std::unique_ptr<EVP_KDF, decltype(&::EVP_KDF_free)> kdf = argon2_kdf();

    if (!kdf) _unlikely {throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "Argon2id needs OpenSSL 3.2 or later");}

    const std::unique_ptr<EVP_KDF_CTX, decltype(&::EVP_KDF_CTX_free)> context{::EVP_KDF_CTX_new(kdf.get()), &::EVP_KDF_CTX_free};
    std::uint32_t memory = cost.memory;
    std::uint32_t iterations = cost.iterations;
    std::uint32_t lanes = cost.lanes;
    std::uint32_t threads = 1;
    // The parameters are not const but only read: no copy of the password here, OpenSSL wipes its own
    OSSL_PARAM params[] = {
        ::OSSL_PARAM_construct_octet_string("pass", const_cast<unsigned char*>(input(password)), password.size()),
        ::OSSL_PARAM_construct_octet_string("salt", const_cast<unsigned char*>(input(salt)), salt.size()),
        ::OSSL_PARAM_construct_uint32("memcost", &memory),
        ::OSSL_PARAM_construct_uint32("iter", &iterations),
        ::OSSL_PARAM_construct_uint32("lanes", &lanes),
        ::OSSL_PARAM_construct_uint32("threads", &threads),
        ::OSSL_PARAM_construct_end(),
    };

    if (!context || ::EVP_KDF_derive(context.get(), reinterpret_cast<unsigned char*>(out.data()), out.size(), params) <= 0) _unlikely {
        ::OPENSSL_cleanse(out.data(), out.size());
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "Argon2id derivation failed");
    }
}

_cold _nodiscard bool x::security::argon2id_available(void) // xstyle: ignore CPP-SINGLE-STATEMENT (argon2_kdf is private to this file)
{
    return argon2_kdf() != nullptr;
}
