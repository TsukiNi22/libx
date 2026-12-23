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
#define _Exception
#define _Attribute
#include <vector>
#include <memory>

_cold _nodiscard x::security::Bytes x::security::sha1(std::string_view data)
{
    x::security::Bytes digest(SHA_DIGEST_LENGTH, '\0');

    ::SHA1(reinterpret_cast<const unsigned char*>(data.data()), data.size(), reinterpret_cast<unsigned char*>(digest.data()));
    return digest;
}

_hot _nodiscard x::security::Bytes x::security::sha256(std::string_view data)
{
    x::security::Bytes digest(SHA256_DIGEST_LENGTH, '\0');

    ::SHA256(reinterpret_cast<const unsigned char*>(data.data()), data.size(), reinterpret_cast<unsigned char*>(digest.data()));
    return digest;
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
    x::security::Bytes mac(EVP_MAX_MD_SIZE, '\0');
    unsigned int size = 0;

    if (!::HMAC(::EVP_sha256(), key.data(), static_cast<int>(key.size()), reinterpret_cast<const unsigned char*>(message.data()), message.size(), reinterpret_cast<unsigned char*>(mac.data()), &size)) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "HMAC-SHA256 failed");
    }
    mac.resize(size);
    return mac;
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
    const std::unique_ptr<EVP_KDF, decltype(&::EVP_KDF_free)> kdf = argon2_kdf();

    if (!kdf) _unlikely {throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "Argon2id needs OpenSSL 3.2 or later");}

    const std::unique_ptr<EVP_KDF_CTX, decltype(&::EVP_KDF_CTX_free)> context{::EVP_KDF_CTX_new(kdf.get()), &::EVP_KDF_CTX_free};
    std::string secret(password); // the parameters are not const
    std::string nonce(salt);
    x::security::Bytes key(length, '\0');
    std::uint32_t memory = cost.memory;
    std::uint32_t iterations = cost.iterations;
    std::uint32_t lanes = cost.lanes;
    std::uint32_t threads = 1;
    OSSL_PARAM params[] = {
        ::OSSL_PARAM_construct_octet_string("pass", secret.data(), secret.size()),
        ::OSSL_PARAM_construct_octet_string("salt", nonce.data(), nonce.size()),
        ::OSSL_PARAM_construct_uint32("memcost", &memory),
        ::OSSL_PARAM_construct_uint32("iter", &iterations),
        ::OSSL_PARAM_construct_uint32("lanes", &lanes),
        ::OSSL_PARAM_construct_uint32("threads", &threads),
        ::OSSL_PARAM_construct_end(),
    };
    const bool derived = context && ::EVP_KDF_derive(context.get(), reinterpret_cast<unsigned char*>(key.data()), key.size(), params) > 0;

    ::OPENSSL_cleanse(secret.data(), secret.size());
    if (!derived) _unlikely {throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "Argon2id derivation failed");}
    return key;
}

_cold _nodiscard bool x::security::argon2id_available(void) // xstyle: ignore CPP-SINGLE-STATEMENT (argon2_kdf is private to this file)
{
    return argon2_kdf() != nullptr;
}
