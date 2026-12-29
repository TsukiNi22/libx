/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file Identity.cpp

File Description:
##  Key of a device and the certificates it signs
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/paths/Paths.hpp"
#include "x/xid/Identity.hpp"
#include "common.hpp"
#include <openssl/x509v3.h>
#include <openssl/x509.h>
#include <openssl/err.h>
#include <openssl/pem.h>
#include <openssl/evp.h>
#include <openssl/ec.h>
#include <algorithm>
#include <cstring>
#include <memory>
#include <ctime>

//----------------------------------------------------------------//
/* DEFINE */
#define X_XID_FILE_MAX (64 * 1024) // of a certificate or an application file

using CertificatePtr = std::unique_ptr<X509, decltype(&::X509_free)>;
using KeyPtr = std::unique_ptr<EVP_PKEY, decltype(&::EVP_PKEY_free)>;
using BioPtr = std::unique_ptr<BIO, decltype(&::BIO_free)>;
using DigestPtr = std::unique_ptr<EVP_MD_CTX, decltype(&::EVP_MD_CTX_free)>;
using NamePtr = std::unique_ptr<X509_NAME, decltype(&::X509_NAME_free)>;

//----------------------------------------------------------------//
/* OpenSSL */
_noreturn static void fail(const std::string& what)
{
    ::ERR_clear_error();
    throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, what);
}

_nodiscard static CertificatePtr read_certificate(std::string_view pem)
{
    const BioPtr bio{::BIO_new_mem_buf(pem.data(), static_cast<int>(pem.size())), &::BIO_free};

    if (!bio || pem.empty()) return {nullptr, &::X509_free};

    CertificatePtr certificate{::PEM_read_bio_X509(bio.get(), nullptr, nullptr, nullptr), &::X509_free};

    ::ERR_clear_error();
    return certificate;
}

_nodiscard static KeyPtr read_key(std::string_view pem)
{
    const BioPtr bio{::BIO_new_mem_buf(pem.data(), static_cast<int>(pem.size())), &::BIO_free};

    if (!bio || pem.empty()) return {nullptr, &::EVP_PKEY_free};

    KeyPtr key{::PEM_read_bio_PrivateKey(bio.get(), nullptr, nullptr, nullptr), &::EVP_PKEY_free};

    ::ERR_clear_error();
    return key;
}

_nodiscard static std::string bio_text(BIO* bio)
{
    const char* data = nullptr;
    const long size = ::BIO_get_mem_data(bio, &data);

    return size > 0 ? std::string(data, static_cast<std::size_t>(size)) : std::string();
}

_nodiscard static std::string certificate_pem(X509* certificate)
{
    const BioPtr bio{::BIO_new(::BIO_s_mem()), &::BIO_free};

    if (!bio || ::PEM_write_bio_X509(bio.get(), certificate) != 1) fail("Certificate export failed");
    return bio_text(bio.get());
}

_nodiscard static std::string key_pem(EVP_PKEY* key)
{
    const BioPtr bio{::BIO_new(::BIO_s_mem()), &::BIO_free};

    if (!bio || ::PEM_write_bio_PrivateKey(bio.get(), key, nullptr, nullptr, 0, nullptr, nullptr) != 1) fail("Key export failed");
    return bio_text(bio.get());
}

_nodiscard static bool p256(const EVP_PKEY* key)
{
    char group[32] = {};
    std::size_t length = 0;

    return key && ::EVP_PKEY_is_a(key, "EC") == 1 && ::EVP_PKEY_get_group_name(key, group, sizeof(group), &length) == 1
        && std::strcmp(group, "prime256v1") == 0;
}

// SHA-256 of the SubjectPublicKeyInfo, hexadecimal
_nodiscard static std::string key_id(EVP_PKEY* key)
{
    unsigned char* der = nullptr;
    const int size = key ? ::i2d_PUBKEY(key, &der) : 0;

    if (size <= 0) return {};

    const std::string id = x::security::to_hex(x::security::sha256(std::string_view(reinterpret_cast<const char*>(der), static_cast<std::size_t>(size))));

    OPENSSL_free(der);
    return id;
}

_nodiscard static bool add_extension(X509* certificate, X509* issuer, const int nid, const std::string& value)
{
    X509V3_CTX context;

    X509V3_set_ctx_nodb(&context);
    ::X509V3_set_ctx(&context, issuer, certificate, nullptr, nullptr, 0);

    X509_EXTENSION* extension = ::X509V3_EXT_conf_nid(nullptr, &context, nid, value.c_str());

    if (!extension) return false;

    const bool added = ::X509_add_ext(certificate, extension, -1) == 1;

    ::X509_EXTENSION_free(extension);
    return added;
}

// Built apart: the names of a certificate are read only since OpenSSL 4
_nodiscard static NamePtr common_name(const std::string& common)
{
    NamePtr name{::X509_NAME_new(), &::X509_NAME_free};

    if (name && ::X509_NAME_add_entry_by_txt(name.get(), "CN", MBSTRING_UTF8, reinterpret_cast<const unsigned char*>(common.c_str()), -1, -1, 0) != 1) name.reset();
    return name;
}

// `device` nullptr: the certificate of the device itself (`subject` is `signer`), else one of its application `app`
_nodiscard static std::string issue(EVP_PKEY* subject, EVP_PKEY* signer, X509* device, const std::string& app)
{
    const CertificatePtr certificate{::X509_new(), &::X509_free};
    const std::string issuer = "xid " + key_id(signer).substr(0, 32);
    x::security::Bytes serial = x::security::random_bytes(16);

    if (!certificate) fail("No certificate");
    serial[0] = static_cast<char>(serial[0] & 0x7F); // positive

    BIGNUM* number = ::BN_bin2bn(reinterpret_cast<const unsigned char*>(serial.data()), static_cast<int>(serial.size()), nullptr);
    const bool numbered = number && ::BN_to_ASN1_INTEGER(number, ::X509_get_serialNumber(certificate.get()));

    ::BN_free(number);

    X509* above = device ? device : certificate.get();
    const NamePtr own = common_name(device ? "xid app " + app : issuer);
    const NamePtr by = common_name(issuer);
    bool done = numbered && ::X509_set_version(certificate.get(), 2) == 1
        && ::X509_gmtime_adj(::X509_getm_notBefore(certificate.get()), -86400) // clocks of the peers
        && ::X509_time_adj_ex(::X509_getm_notAfter(certificate.get()), device ? X_XID_APP_DAYS : X_XID_DEVICE_DAYS, 0, nullptr)
        && ::X509_set_pubkey(certificate.get(), subject) == 1
        && own && ::X509_set_subject_name(certificate.get(), own.get()) == 1
        && by && ::X509_set_issuer_name(certificate.get(), by.get()) == 1
        && add_extension(certificate.get(), above, NID_basic_constraints, device ? "critical,CA:FALSE" : "critical,CA:TRUE,pathlen:0")
        && add_extension(certificate.get(), above, NID_key_usage, device ? "critical,digitalSignature" : "critical,digitalSignature,keyCertSign")
        && add_extension(certificate.get(), above, NID_subject_key_identifier, "hash")
        && add_extension(certificate.get(), above, NID_authority_key_identifier, "keyid:always");

    if (device) {
        done = done && add_extension(certificate.get(), above, NID_subject_alt_name, "URI:" X_XID_APP_URI + app)
            && add_extension(certificate.get(), above, NID_ext_key_usage, "clientAuth,serverAuth");
    }
    if (!done || ::X509_sign(certificate.get(), signer, ::EVP_sha256()) <= 0) fail("Certificate generation failed");
    return certificate_pem(certificate.get());
}

// The application named by the alternative name, "" unless there is exactly one
_nodiscard static std::string named_app(X509* certificate)
{
    GENERAL_NAMES* names = static_cast<GENERAL_NAMES*>(::X509_get_ext_d2i(certificate, NID_subject_alt_name, nullptr, nullptr));
    const std::string_view prefix = X_XID_APP_URI;
    std::string app;
    int found = 0;

    for (int i = 0; i < sk_GENERAL_NAME_num(names); ++i) {
        const GENERAL_NAME* name = sk_GENERAL_NAME_value(names, i);

        if (name->type != GEN_URI) continue;

        const std::string_view uri(reinterpret_cast<const char*>(::ASN1_STRING_get0_data(name->d.uniformResourceIdentifier)),
            static_cast<std::size_t>(::ASN1_STRING_length(name->d.uniformResourceIdentifier)));

        if (!uri.starts_with(prefix)) continue;
        app = uri.substr(prefix.size());
        ++found;
    }
    ::GENERAL_NAMES_free(names);
    return found == 1 ? app : std::string();
}

_nodiscard static x::security::Bytes signed_message(std::string_view domain, std::string_view data)
{
    x::security::Bytes message(domain);

    message += '\0';
    message += data;
    return message;
}

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold _nodiscard std::filesystem::path x::xid::default_home(void) // xstyle: ignore CPP-SINGLE-STATEMENT (Paths is not in the public header)
{
    return x::app::Paths("xid").data();
}

_nodiscard bool x::xid::valid_app_name(std::string_view name)
{
    return !name.empty() && name.size() <= X_XID_APP_NAME_MAX && std::all_of(name.begin(), name.end(), [](const char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
    });
}

_nodiscard std::string x::xid::device_id(std::string_view certificate)
{
    const CertificatePtr cert = read_certificate(certificate);

    if (!cert) return {};

    EVP_PKEY* key = ::X509_get0_pubkey(cert.get());
    const bool device = p256(key) && (::X509_get_extension_flags(cert.get()) & EXFLAG_CA) != 0
        && ::X509_get_pathlen(cert.get()) == 0 && ::X509_verify(cert.get(), key) == 1;

    ::ERR_clear_error();
    return device ? key_id(key) : std::string();
}

_nodiscard bool x::xid::verify_signature(std::string_view certificate, std::string_view domain, std::string_view data, std::string_view signature)
{
    const CertificatePtr cert = read_certificate(certificate);
    const DigestPtr context{::EVP_MD_CTX_new(), &::EVP_MD_CTX_free};
    EVP_PKEY* key = cert ? ::X509_get0_pubkey(cert.get()) : nullptr;

    if (!context || !p256(key) || ::EVP_DigestVerifyInit(context.get(), nullptr, ::EVP_sha256(), nullptr, key) != 1) {
        ::ERR_clear_error();
        return false;
    }

    const x::security::Bytes message = signed_message(domain, data);
    const bool valid = ::EVP_DigestVerify(context.get(), reinterpret_cast<const unsigned char*>(signature.data()), signature.size(),
        reinterpret_cast<const unsigned char*>(message.data()), message.size()) == 1;

    ::ERR_clear_error();
    return valid;
}

_nodiscard std::optional<std::string> x::xid::app_device(const std::vector<std::string>& chain, std::string_view app)
{
    if (chain.size() < 2 || !x::xid::valid_app_name(app)) return std::nullopt;

    const std::string id = x::xid::device_id(chain[1]);
    const CertificatePtr leaf = read_certificate(chain[0]);
    const CertificatePtr device = read_certificate(chain[1]);

    if (id.empty() || !leaf || !device) return std::nullopt;

    const std::time_t now = std::time(nullptr);
    const int started = ::ASN1_TIME_cmp_time_t(::X509_get0_notBefore(leaf.get()), now); // -2: unreadable
    const bool valid = ::X509_verify(leaf.get(), ::X509_get0_pubkey(device.get())) == 1
        && (::X509_get_extension_flags(leaf.get()) & EXFLAG_CA) == 0
        && (started == -1 || started == 0)
        && ::ASN1_TIME_cmp_time_t(::X509_get0_notAfter(leaf.get()), now) == 1
        && named_app(leaf.get()) == app;

    ::ERR_clear_error();
    if (!valid) return std::nullopt;
    return id;
}

//----------------------------------------------------------------//
/* CLASS */
void x::xid::Identity::load_(void)
{
    x::app::make_private_folder(this->_home);

    const x::xid::detail::FolderLock lock(this->_home);
    const std::filesystem::path file = this->_home / "device.pem";
    const std::string name = x::xid::detail::secret_name(this->_home, "key");
    std::optional<std::string> key = this->_secrets.get(name);
    std::optional<std::string> certificate = x::app::read_file(file, X_XID_FILE_MAX);

    // Never a new key over a certificate: every device paired with this one would be lost without a word
    if (certificate && !key) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "The key of this device can't be read (locked keyring?)");
    }
    if (!key) {
        const KeyPtr made{EVP_EC_gen("P-256"), &::EVP_PKEY_free};

        if (!made) fail("No device key");
        key = key_pem(made.get());
        this->_secrets.set(name, *key);
    }

    const KeyPtr pkey = read_key(*key);

    if (!p256(pkey.get())) _unlikely {throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "The key of this device is broken");}
    if (!certificate) {
        certificate = issue(pkey.get(), pkey.get(), nullptr, "");
        x::app::write_file(file, *certificate, x::app::Access::Private);
    }
    this->_id = x::xid::device_id(*certificate);
    if (this->_id.empty() || this->_id != key_id(pkey.get())) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "The certificate of this device is not the one of its key: " + file.string());
    }
    this->_certificate = std::move(*certificate);
    this->_key = std::move(*key);
}

// Of this device, for this application, in its dates with a third of its life left, and matching its key
_nodiscard static bool usable(const x::security::Identity& made, const std::string& device, std::string_view app)
{
    const CertificatePtr leaf = read_certificate(made.certificate);
    const KeyPtr key = read_key(made.key);
    const bool matching = leaf && key && ::X509_check_private_key(leaf.get(), key.get()) == 1;

    ::ERR_clear_error();
    return matching && x::security::certificate_valid_for(made.certificate, std::chrono::days(X_XID_APP_DAYS / 3))
        && x::xid::app_device({made.certificate, device}, app).has_value();
}

_nodiscard x::security::Identity x::xid::Identity::app(std::string_view name)
{
    if (!x::xid::valid_app_name(name)) _unlikely {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Not a name of application: " + std::string(name));
    }

    const std::lock_guard<std::mutex> guard(this->_lock);
    const auto cached = this->_apps.find(name);

    if (cached != this->_apps.end() && usable(cached->second, this->_certificate, name)) return cached->second;

    const x::xid::detail::FolderLock lock(this->_home);
    const std::filesystem::path folder = this->_home / "apps";
    const std::filesystem::path file = folder / (std::string(name) + ".pem");
    std::string content = x::app::read_file(file, X_XID_FILE_MAX).value_or("");
    const std::size_t at = content.find("-----BEGIN CERTIFICATE-----");
    x::security::Identity made;

    if (at != std::string::npos) made = {content.substr(at), content.substr(0, at)};
    if (!usable(made, this->_certificate, name)) {
        const KeyPtr key{EVP_EC_gen("P-256"), &::EVP_PKEY_free};
        const KeyPtr signer = read_key(this->_key);
        const CertificatePtr device = read_certificate(this->_certificate);

        if (!key || !signer || !device) fail("No key for the application");
        made = {issue(key.get(), signer.get(), device.get(), std::string(name)) + this->_certificate, key_pem(key.get())};
        x::app::make_private_folder(folder);
        content = made.key + made.certificate;
        x::app::write_file(file, content, x::app::Access::Private);
    }
    x::security::wipe(content);
    return this->_apps.insert_or_assign(std::string(name), std::move(made)).first->second;
}

_nodiscard x::security::Bytes x::xid::Identity::sign(std::string_view domain, std::string_view data) const
{
    const KeyPtr key = read_key(this->_key);
    const DigestPtr context{::EVP_MD_CTX_new(), &::EVP_MD_CTX_free};
    const x::security::Bytes message = signed_message(domain, data);
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(message.data());
    std::size_t size = 0;

    if (!key || !context || ::EVP_DigestSignInit(context.get(), nullptr, ::EVP_sha256(), nullptr, key.get()) != 1
        || ::EVP_DigestSign(context.get(), nullptr, &size, bytes, message.size()) != 1) fail("Can't sign");

    x::security::Bytes signature(size, '\0');

    if (::EVP_DigestSign(context.get(), reinterpret_cast<unsigned char*>(signature.data()), &size, bytes, message.size()) != 1) fail("Can't sign");
    signature.resize(size);
    return signature;
}

_nodiscard x::security::SecretBackend x::xid::Identity::backend(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (the header keeps the store private)
{
    return this->_secrets.backend();
}

_cold x::xid::Identity::Identity(std::filesystem::path home, const std::optional<bool> keyring)
: _home{std::move(home)}, _secrets{"xid", this->_home, "provider", keyring}
{
    this->load_();
}

x::xid::Identity::~Identity()
{
    x::security::wipe(this->_key);
    for (auto& [name, made]: this->_apps) x::security::wipe(made.key);
}
