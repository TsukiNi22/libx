/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file Context.cpp

File Description:
##  Post-quantum TLS 1.3 settings of a server or of a client, TLS settings of a client of any web server
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/platform/authorities.hpp"
#include "x/security/tls/Context.hpp"
#include "x/security/tls/policy.hpp"
#include "x/app/paths/files.hpp"
#include "x/app/text.hpp"
#include <openssl/crypto.h>
#include <openssl/x509.h>
#include <openssl/ssl.h>
#include <openssl/pem.h>
#include <openssl/err.h>
#include <algorithm>
#include <optional>
#include <mutex>
#include <map>

//----------------------------------------------------------------//
/* DEFINE */
// Servers of others: larger curves too, a certificate of TLS 1.2 having to use one of the list
#define X_TLS_GROUPS_WEB "X25519MLKEM768:X25519:secp256r1:secp384r1:secp521r1"
#define X_TLS_GROUPS_WEB_CLASSIC "X25519:secp256r1:secp384r1:secp521r1"
#define X_TLS12_CIPHERS "ECDHE+AESGCM:ECDHE+CHACHA20:DHE+AESGCM:DHE+CHACHA20" // forward secrecy and AEAD only

using SslContextPtr = std::shared_ptr<SSL_CTX>;

// Identities of a server by name, read by the handshakes
struct NamedIdentities {
    std::map<std::string, SslContextPtr> contexts; // <name in lower case, context serving its identity>
    std::mutex lock;
};

struct x::security::Context::State {
    x::security::TlsRole role = x::security::TlsRole::Server;
    bool strictPq = false;
    SslContextPtr context;
    NamedIdentities named;
};

_noreturn static void tls_error(const std::string& what)
{
    char text[256] = "unknown error";
    const unsigned long code = ::ERR_get_error();

    if (code != 0) ::ERR_error_string_n(code, text, sizeof(text));
    ::ERR_clear_error();
    throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, what + ": " + text);
}

_nodiscard static SslContextPtr new_context(const x::security::TlsRole role, const bool strictPq)
{
    SslContextPtr context{::SSL_CTX_new(role == x::security::TlsRole::Server ? ::TLS_server_method() : ::TLS_client_method()), &::SSL_CTX_free};
    const char* groups = !x::security::pq_available() ? X_TLS_GROUPS_CLASSIC : (strictPq ? X_TLS_GROUPS_STRICT : X_TLS_GROUPS);

    if (!context) tls_error("No TLS context");
    if (::SSL_CTX_set_min_proto_version(context.get(), TLS1_3_VERSION) != 1
        || ::SSL_CTX_set_max_proto_version(context.get(), TLS1_3_VERSION) != 1
        || SSL_CTX_set1_groups_list(context.get(), const_cast<char*>(groups)) != 1) {
        tls_error("TLS 1.3 settings refused");
    }
    (void)::SSL_CTX_set_options(context.get(), SSL_OP_NO_TICKET | SSL_OP_NO_COMPRESSION);
    (void)::SSL_CTX_set_num_tickets(context.get(), 0);
    (void)SSL_CTX_set_session_cache_mode(context.get(), SSL_SESS_CACHE_OFF);
    (void)SSL_CTX_set_mode(context.get(), SSL_MODE_ACCEPT_MOVING_WRITE_BUFFER | SSL_MODE_RELEASE_BUFFERS);
    return context;
}

static void use_identity(SSL_CTX* context, const x::security::Identity& identity)
{
    const std::unique_ptr<BIO, decltype(&::BIO_free)> certificates{::BIO_new_mem_buf(identity.certificate.data(), static_cast<int>(identity.certificate.size())), &::BIO_free};
    const std::unique_ptr<BIO, decltype(&::BIO_free)> keys{::BIO_new_mem_buf(identity.key.data(), static_cast<int>(identity.key.size())), &::BIO_free};

    if (!certificates || !keys) tls_error("No TLS identity");

    X509* leaf = ::PEM_read_bio_X509(certificates.get(), nullptr, nullptr, nullptr);

    if (!leaf || ::SSL_CTX_use_certificate(context, leaf) != 1) {
        ::X509_free(leaf);
        tls_error("Bad TLS certificate");
    }
    ::X509_free(leaf);

    // The rest of the chain
    while (X509* next = ::PEM_read_bio_X509(certificates.get(), nullptr, nullptr, nullptr)) {
        if (SSL_CTX_add0_chain_cert(context, next) != 1) {
            ::X509_free(next);
            tls_error("Bad TLS certificate chain");
        }
    }
    ::ERR_clear_error(); // end of the chain

    EVP_PKEY* key = ::PEM_read_bio_PrivateKey(keys.get(), nullptr, nullptr, nullptr);
    const bool used = key && ::SSL_CTX_use_PrivateKey(context, key) == 1 && ::SSL_CTX_check_private_key(context) == 1;

    ::EVP_PKEY_free(key);
    if (!used) tls_error("Bad TLS private key");
}

// The authorities of a PEM file, instead of those of the system
static void trust_file(SSL_CTX* context, const std::filesystem::path& authority)
{
    const std::optional<std::string> content = x::app::read_file(authority);

    if (!content) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "No authority file");

    const std::unique_ptr<BIO, decltype(&::BIO_free)> certificates{::BIO_new_mem_buf(content->data(), static_cast<int>(content->size())), &::BIO_free};
    X509_STORE* store = ::SSL_CTX_get_cert_store(context);
    std::size_t count = 0;

    if (!certificates) tls_error("Authority file not read");
    while (X509* certificate = ::PEM_read_bio_X509(certificates.get(), nullptr, nullptr, nullptr)) {
        const bool added = ::X509_STORE_add_cert(store, certificate) == 1;

        ::X509_free(certificate);
        if (!added) tls_error("Authority refused");
        ++count;
    }
    ::ERR_clear_error(); // end of the file
    if (count == 0) throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "No certificate in the authority file");
}

// A client is known by the fingerprint of its certificate, not by who signed it
static int accept_certificate(int, X509_STORE_CTX*)
{
    return 1;
}

// SNI of the client: the identity registered for this name, else the default one
static int select_identity(SSL* ssl, int*, void* argument)
{
    const char* name = ::SSL_get_servername(ssl, TLSEXT_NAMETYPE_host_name);

    if (!name) return SSL_TLSEXT_ERR_OK;

    NamedIdentities& named = *static_cast<NamedIdentities*>(argument);
    const std::lock_guard lock(named.lock);
    const auto it = named.contexts.find(x::app::lower(name));

    if (it != named.contexts.end()) (void)::SSL_set_SSL_CTX(ssl, it->second.get()); // the connection keeps its own reference
    return SSL_TLSEXT_ERR_OK;
}

void x::security::Context::setNamed(std::string_view name, const x::security::Identity& identity)
{
    const std::string key = x::app::lower(name);
    SslContextPtr context;

    if (key.empty()) return;
    if (!identity.certificate.empty()) {
        context = new_context(this->_state->role, this->_state->strictPq);
        use_identity(context.get(), identity);
    }

    const std::lock_guard lock(this->_state->named.lock);

    if (context) this->_state->named.contexts[key] = std::move(context);
    else this->_state->named.contexts.erase(key);
}

_nodiscard x::security::TlsRole x::security::Context::role(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (state is private to this file)
{
    return this->_state->role;
}

_nodiscard void* x::security::Context::handle(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (state is private to this file)
{
    return this->_state->context.get();
}

_cold _nodiscard x::security::Context x::security::Context::server(const x::security::Identity& identity, const bool strictPq)
{
    x::security::Context context(x::security::TlsRole::Server, strictPq);

    use_identity(context._state->context.get(), identity);
    (void)SSL_CTX_set_tlsext_servername_callback(context._state->context.get(), &select_identity);
    (void)SSL_CTX_set_tlsext_servername_arg(context._state->context.get(), &context._state->named);
    return context;
}

_cold _nodiscard x::security::Context x::security::Context::client(const bool strictPq)
{
    x::security::Context context(x::security::TlsRole::Client, strictPq);

    ::SSL_CTX_set_verify(context._state->context.get(), SSL_VERIFY_NONE, nullptr); // pinned by the caller
    return context;
}

_cold _nodiscard x::security::Context x::security::Context::web(const std::filesystem::path& authority)
{
    x::security::Context context(x::security::TlsRole::Client, false);
    SSL_CTX* handle = context._state->context.get();
    const char* groups = x::security::pq_available() ? X_TLS_GROUPS_WEB : X_TLS_GROUPS_WEB_CLASSIC;

    // Servers of others: TLS 1.2 still answers
    if (::SSL_CTX_set_min_proto_version(handle, TLS1_2_VERSION) != 1
        || ::SSL_CTX_set_max_proto_version(handle, 0) != 1
        || SSL_CTX_set1_groups_list(handle, const_cast<char*>(groups)) != 1
        || ::SSL_CTX_set_cipher_list(handle, X_TLS12_CIPHERS) != 1) {
        tls_error("TLS settings refused");
    }
    (void)::SSL_CTX_set_options(handle, SSL_OP_NO_RENEGOTIATION);
    ::SSL_CTX_set_verify(handle, SSL_VERIFY_PEER, nullptr); // the Session checks the name too
    if (authority.empty()) x::security::platform::load_authorities(handle);
    else trust_file(handle, authority);
    return context;
}

void x::security::detail::ignore_authorities(const x::security::Context& context) // xstyle: ignore CPP-SINGLE-STATEMENT (keeps OpenSSL out of the header)
{
    ::SSL_CTX_set_verify(static_cast<SSL_CTX*>(context.handle()), SSL_VERIFY_NONE, nullptr);
}

void x::security::detail::require_peer_certificate(const x::security::Context& context) // xstyle: ignore CPP-SINGLE-STATEMENT (keeps OpenSSL out of the header)
{
    ::SSL_CTX_set_verify(static_cast<SSL_CTX*>(context.handle()), SSL_VERIFY_PEER | SSL_VERIFY_FAIL_IF_NO_PEER_CERT, &accept_certificate);
}

void x::security::detail::present_identity(const x::security::Context& context, const x::security::Identity& identity) // xstyle: ignore CPP-SINGLE-STATEMENT (use_identity is private to this file)
{
    use_identity(static_cast<SSL_CTX*>(context.handle()), identity);
}

x::security::Context& x::security::Context::operator=(Context&& other) noexcept = default;

x::security::Context::Context(const x::security::TlsRole role, const bool strictPq)
: _state{std::make_unique<State>()}
{
    this->_state->role = role;
    this->_state->strictPq = strictPq;
    this->_state->context = new_context(role, strictPq);
}

x::security::Context::Context(Context&& other) noexcept = default;

x::security::Context::~Context() = default;

_cold _nodiscard bool x::security::pq_available(void) // xstyle: ignore CPP-SINGLE-STATEMENT (keeps OpenSSL out of the header)
{
    return ::OpenSSL_version_num() >= 0x30500000UL; // ML-KEM
}

_cold _nodiscard std::string x::security::tls_summary(void)
{
    const std::string version = ::OpenSSL_version(OPENSSL_VERSION);

    if (x::security::pq_available()) return "TLS 1.3 / X25519MLKEM768 hybrid (" + version + ")";
    return "TLS 1.3 / X25519, no post-quantum (" + version + ": 3.5 needed for ML-KEM)";
}
