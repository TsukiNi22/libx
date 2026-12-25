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
##  @file Certificate.cpp

File Description:
##  Self-signed TLS identity of a host (ECDSA P-256), pinned by its clients
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/tls/Certificate.hpp"
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/system.hpp"
#include "words.hpp"
#include <openssl/x509v3.h>
#include <openssl/x509.h>
#include <openssl/pem.h>
#include <openssl/evp.h>
#include <openssl/ec.h>
#include <functional>
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cctype>
#include <memory>
#include <ctime>

//----------------------------------------------------------------//
/* DEFINE */
#define X_CERTIFICATE_RENEWAL std::chrono::days(7) // regenerated when it expires before
#define X_FINGERPRINT_WORD_BITS 11 // a list of 2048 words
#define X_FINGERPRINT_WORDS 23 // 253 of the 256 bits of a fingerprint

using CertificatePtr = std::unique_ptr<X509, decltype(&::X509_free)>;
using KeyPtr = std::unique_ptr<EVP_PKEY, decltype(&::EVP_PKEY_free)>;
using BioPtr = std::unique_ptr<BIO, decltype(&::BIO_free)>;

_nodiscard static CertificatePtr read_certificate(std::string_view pem)
{
    const BioPtr bio{::BIO_new_mem_buf(pem.data(), static_cast<int>(pem.size())), &::BIO_free};

    if (!bio || pem.empty()) return {nullptr, &::X509_free};
    return {::PEM_read_bio_X509(bio.get(), nullptr, nullptr, nullptr), &::X509_free};
}

_nodiscard static bool matching_key(std::string_view certificate, std::string_view key)
{
    const CertificatePtr cert = read_certificate(certificate);
    const BioPtr bio{::BIO_new_mem_buf(key.data(), static_cast<int>(key.size())), &::BIO_free};

    if (!cert || !bio || key.empty()) return false;

    const KeyPtr pkey{::PEM_read_bio_PrivateKey(bio.get(), nullptr, nullptr, nullptr), &::EVP_PKEY_free};

    return pkey && ::X509_check_private_key(cert.get(), pkey.get()) == 1;
}

_nodiscard static std::string bio_text(BIO* bio)
{
    const char* data = nullptr;
    const long size = ::BIO_get_mem_data(bio, &data);

    return size > 0 ? std::string(data, static_cast<std::size_t>(size)) : std::string();
}

_nodiscard static bool add_extension(X509* cert, const int nid, const std::string& value)
{
    X509V3_CTX context;

    X509V3_set_ctx_nodb(&context);
    ::X509V3_set_ctx(&context, cert, cert, nullptr, nullptr, 0);

    X509_EXTENSION* extension = ::X509V3_EXT_conf_nid(nullptr, &context, nid, value.c_str());

    if (!extension) return false;

    const bool added = ::X509_add_ext(cert, extension, -1) == 1;

    ::X509_EXTENSION_free(extension);
    return added;
}

// A name or an address becomes one entry of the alternative names: no separator of the list in it
_nodiscard static bool safe_entry(std::string_view value)
{
    return !value.empty() && value.size() <= 253 && std::all_of(value.begin(), value.end(), [](const char c) {
        return std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '-' || c == ':' || c == '_';
    });
}

_nodiscard static std::string alternative_names(const x::security::CertificateOptions& options, const std::string& host)
{
    std::vector<std::string> names = {"DNS:localhost", "IP:127.0.0.1", "IP:::1"};
    const std::function<void(const std::string&, const std::string&)> add = [&names](const std::string& type, const std::string& value) {
        const std::string entry = type + value;

        if (safe_entry(value) && std::find(names.begin(), names.end(), entry) == names.end()) names.push_back(entry);
    };
    std::string list;

    add("DNS:", host);
    for (const std::string& name: options.names) add("DNS:", name);
    for (const std::string& address: options.addresses) add("IP:", address.substr(0, address.find('%')));
    for (const std::string& name: names) {
        if (!list.empty()) list += ',';
        list += name;
    }
    return list;
}

_cold _nodiscard x::security::Identity x::security::generate_identity(const x::security::CertificateOptions& options)
{
    const KeyPtr key{EVP_EC_gen("P-256"), &::EVP_PKEY_free};
    const CertificatePtr cert{::X509_new(), &::X509_free};
    const std::string host = x::app::host_name();

    if (!key || !cert) _unlikely {throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "No certificate key");}

    // Random positive serial number
    x::security::Bytes serial = x::security::random_bytes(16);

    serial[0] = static_cast<char>(serial[0] & 0x7F);

    BIGNUM* number = ::BN_bin2bn(reinterpret_cast<const unsigned char*>(serial.data()), static_cast<int>(serial.size()), nullptr);
    const bool numbered = number && ::BN_to_ASN1_INTEGER(number, ::X509_get_serialNumber(cert.get()));

    ::BN_free(number);

    bool done = numbered && ::X509_set_version(cert.get(), 2) == 1
        && ::X509_gmtime_adj(::X509_getm_notBefore(cert.get()), -3600) // clocks of the clients
        && ::X509_time_adj_ex(::X509_getm_notAfter(cert.get()), static_cast<int>(options.lifetime.count()), 0, nullptr)
        && ::X509_set_pubkey(cert.get(), key.get()) == 1;
    // Built apart: the name of a certificate is read only since OpenSSL 4
    const std::unique_ptr<X509_NAME, decltype(&::X509_NAME_free)> name{::X509_NAME_new(), &::X509_NAME_free};
    const std::string common = (options.app + " " + host).substr(0, 64);

    done = done && name
        && ::X509_NAME_add_entry_by_txt(name.get(), "CN", MBSTRING_UTF8, reinterpret_cast<const unsigned char*>(common.c_str()), -1, -1, 0) == 1
        && ::X509_NAME_add_entry_by_txt(name.get(), "O", MBSTRING_UTF8, reinterpret_cast<const unsigned char*>(options.app.c_str()), -1, -1, 0) == 1
        && ::X509_set_subject_name(cert.get(), name.get()) == 1
        && ::X509_set_issuer_name(cert.get(), name.get()) == 1
        && add_extension(cert.get(), NID_subject_alt_name, alternative_names(options, host))
        && add_extension(cert.get(), NID_basic_constraints, "critical,CA:FALSE")
        && add_extension(cert.get(), NID_key_usage, "critical,digitalSignature")
        && add_extension(cert.get(), NID_ext_key_usage, "serverAuth")
        && add_extension(cert.get(), NID_subject_key_identifier, "hash")
        && ::X509_sign(cert.get(), key.get(), ::EVP_sha256()) > 0;
    if (!done) _unlikely {throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "Certificate generation failed");}

    const BioPtr certificateBio{::BIO_new(::BIO_s_mem()), &::BIO_free};
    const BioPtr keyBio{::BIO_new(::BIO_s_mem()), &::BIO_free};

    if (!certificateBio || !keyBio
        || ::PEM_write_bio_X509(certificateBio.get(), cert.get()) != 1
        || ::PEM_write_bio_PrivateKey(keyBio.get(), key.get(), nullptr, nullptr, 0, nullptr, nullptr) != 1) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "Certificate export failed");
    }
    return {bio_text(certificateBio.get()), bio_text(keyBio.get())};
}

_nodiscard x::security::Bytes x::security::certificate_fingerprint(std::string_view pem)
{
    const CertificatePtr cert = read_certificate(pem);

    if (!cert) return {};

    unsigned char* der = nullptr;
    const int size = ::i2d_X509(cert.get(), &der);

    if (size <= 0) return {};

    const x::security::Bytes fingerprint = x::security::sha256(std::string_view(reinterpret_cast<const char*>(der), static_cast<std::size_t>(size)));

    OPENSSL_free(der);
    return fingerprint;
}

_nodiscard bool x::security::certificate_valid_for(std::string_view pem, const std::chrono::seconds duration)
{
    const CertificatePtr cert = read_certificate(pem);

    if (!cert) return false;

    const std::time_t until = std::time(nullptr) + static_cast<std::time_t>(duration.count());

    return ::ASN1_TIME_cmp_time_t(::X509_get0_notAfter(cert.get()), until) > 0;
}

_nodiscard bool x::security::certificate_covers(std::string_view pem, std::string_view name)
{
    const CertificatePtr cert = read_certificate(pem);

    if (!cert || name.empty()) return false;
    return ::X509_check_host(cert.get(), name.data(), name.size(), X509_CHECK_FLAG_NEVER_CHECK_SUBJECT, nullptr) == 1;
}

_nodiscard std::string x::security::fingerprint_text(std::string_view fingerprint)
{
    constexpr std::string_view digits = "0123456789ABCDEF";
    std::string text;

    for (const char c: fingerprint) {
        if (!text.empty()) text += ':';
        text += digits[static_cast<unsigned char>(c) >> 4];
        text += digits[static_cast<unsigned char>(c) & 0x0F];
    }
    return text;
}

_nodiscard std::string x::security::fingerprint_short(std::string_view fingerprint)
{
    constexpr std::string_view digits = "0123456789ABCDEF";
    const std::string_view head = fingerprint.substr(0, 8);
    std::string text;

    for (std::size_t i = 0; i < head.size(); ++i) {
        if (i != 0 && i % 2 == 0) text += ' ';
        text += digits[static_cast<unsigned char>(head[i]) >> 4];
        text += digits[static_cast<unsigned char>(head[i]) & 0x0F];
    }
    return text;
}

_nodiscard std::string x::security::fingerprint_words(std::string_view fingerprint, const std::size_t count)
{
    if (fingerprint.empty()) return {}; // not a certificate, as the other texts of it
    if (count > X_FINGERPRINT_WORDS || count * X_FINGERPRINT_WORD_BITS > fingerprint.size() * 8) _unlikely {
        // Fewer words than asked would be compared as if they were as strong
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Not enough of a fingerprint for these words");
    }

    std::string text;
    std::uint32_t pending = 0; // bits read, the low ones not yet in a word
    std::size_t bits = 0;
    std::size_t at = 0;

    for (std::size_t word = 0; word < count; ++word) {
        while (bits < X_FINGERPRINT_WORD_BITS) {
            pending = (pending << 8) | static_cast<unsigned char>(fingerprint[at++]);
            bits += 8;
        }
        bits -= X_FINGERPRINT_WORD_BITS;
        if (!text.empty()) text += '-';
        text += x::security::detail::fingerprint_word(pending >> bits);
    }
    return text;
}

void x::security::Certificate::load(const x::security::CertificateOptions& options, const bool regenerate)
{
    const std::filesystem::path certificateFile = this->_folder / "cert.pem";
    const std::filesystem::path keyFile = this->_folder / "key.pem";
    x::security::Identity identity;

    if (!regenerate) {
        try {
            identity.certificate = x::app::read_file(certificateFile, 1024 * 1024).value_or("");
            identity.key = x::app::read_file(keyFile, 1024 * 1024).value_or("");
        } catch (const utils::exception::IException&) {
            identity = {}; // unreadable: replaced
        }
    }
    if (!x::security::certificate_valid_for(identity.certificate, X_CERTIFICATE_RENEWAL) || !matching_key(identity.certificate, identity.key)) {
        identity = x::security::generate_identity(options);
        x::app::make_private_folder(this->_folder);
        x::app::write_file(keyFile, identity.key, x::app::Access::Private);
        x::app::write_file(certificateFile, identity.certificate, x::app::Access::Private);
    }
    this->_identity = std::move(identity);
    this->_fingerprint = x::security::certificate_fingerprint(this->_identity.certificate);
}
