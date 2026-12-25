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
##  @file Session.cpp

File Description:
##  One TLS connection over memory, the caller moving the bytes of the network
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/tls/Session.hpp"
#include "x/security/crypto/hash.hpp"
#include <openssl/x509v3.h>
#include <openssl/x509.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/pem.h>
#include <algorithm>
#include <climits>
#include <memory>
#include <array>

struct x::security::Session::Impl {
    SSL* ssl = nullptr;
    BIO* input = nullptr; // network -> TLS, owned by ssl
    BIO* output = nullptr; // TLS -> network, owned by ssl
    std::string waiting; // plain bytes sent before the end of the handshake
    std::string error;
    bool established = false;
    bool closed = false;

    ~Impl() {::SSL_free(this->ssl);};

    bool fail(const int result)
    {
        const int reason = ::SSL_get_error(this->ssl, result);

        if (reason == SSL_ERROR_WANT_READ || reason == SSL_ERROR_WANT_WRITE) return false;
        this->closed = true;
        if (reason != SSL_ERROR_ZERO_RETURN) {
            const unsigned long code = ::ERR_get_error();
            const long verified = ::SSL_get_verify_result(this->ssl);
            char text[256] = "connection refused by TLS";

            if (code != 0) ::ERR_error_string_n(code, text, sizeof(text));
            this->error = text;
            // A client checking the certificate says why it refused it
            if (!::SSL_is_server(this->ssl) && (::SSL_get_verify_mode(this->ssl) & SSL_VERIFY_PEER) != 0 && verified != X509_V_OK) {
                this->error = std::string("certificate refused: ") + ::X509_verify_cert_error_string(verified);
            }
        }
        ::ERR_clear_error();
        return true;
    };

    bool write(std::string_view plain)
    {
        while (!plain.empty()) {
            const int size = static_cast<int>(std::min<std::size_t>(plain.size(), INT_MAX / 2));
            const int written = ::SSL_write(this->ssl, plain.data(), size);

            // The output is a memory buffer: nothing but an error stops a write
            if (written <= 0) {
                (void)this->fail(written);
                return false;
            }
            plain.remove_prefix(static_cast<std::size_t>(written));
        }
        return true;
    };

    void handshake(void)
    {
        const int result = ::SSL_do_handshake(this->ssl);

        if (result != 1) {
            (void)this->fail(result);
            return;
        }
        this->established = true;
        if (!this->waiting.empty()) (void)this->write(this->waiting);
        this->waiting.clear();
    };
};

/*
 * The name asked to the server (SNI) and, for a context checking certificates, expected in the one it shows.
 * An IP address is expected among the addresses of the certificate and never sent (RFC 6066).
 */
static void expect_name(SSL* ssl, std::string_view serverName)
{
    const bool checked = (::SSL_get_verify_mode(ssl) & SSL_VERIFY_PEER) != 0;
    const bool address = serverName.find(':') != std::string_view::npos || serverName.find_first_not_of("0123456789.") == std::string_view::npos;
    std::string name(address ? serverName.substr(0, serverName.find('%')) : serverName); // without the zone

    if (!address && name.ends_with('.')) name.pop_back();
    if (!name.empty() && !address) (void)SSL_set_tlsext_host_name(ssl, const_cast<char*>(name.c_str()));
    if (!checked) return;

    bool expected = false;

    if (!name.empty() && address) {
        expected = ::X509_VERIFY_PARAM_set1_ip_asc(::SSL_get0_param(ssl), name.c_str()) == 1;
    } else if (!name.empty()) {
        ::SSL_set_hostflags(ssl, X509_CHECK_FLAG_NO_PARTIAL_WILDCARDS);
        expected = ::SSL_set1_host(ssl, name.c_str()) == 1;
    }
    if (!expected) throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "No server name to check the certificate against");
}

_hot bool x::security::Session::feed(std::string_view network, std::string& plain)
{
    Impl& tls = *this->_impl;

    if (tls.closed) return false;
    while (!network.empty()) {
        const int size = static_cast<int>(std::min<std::size_t>(network.size(), INT_MAX / 2));
        const int written = ::BIO_write(tls.input, network.data(), size);

        if (written <= 0) {
            tls.closed = true;
            tls.error = "TLS buffer full";
            return false;
        }
        network.remove_prefix(static_cast<std::size_t>(written));
    }
    if (!tls.established) tls.handshake();
    if (!tls.established) return !tls.closed;

    std::array<char, 16384> buffer;

    while (!tls.closed) {
        const int size = ::SSL_read(tls.ssl, buffer.data(), static_cast<int>(buffer.size()));

        if (size <= 0) {
            (void)tls.fail(size);
            break;
        }
        plain.append(buffer.data(), static_cast<std::size_t>(size));
    }
    return !tls.closed;
}

_hot bool x::security::Session::send(std::string_view plain)
{
    if (this->_impl->closed) return false;
    if (!this->_impl->established) {
        this->_impl->waiting.append(plain);
        return true;
    }
    return this->_impl->write(plain);
}

_hot _nodiscard std::string x::security::Session::take(void)
{
    const std::size_t size = ::BIO_ctrl_pending(this->_impl->output);
    std::string network(size, '\0');

    if (size == 0) return network;

    const int read = ::BIO_read(this->_impl->output, network.data(), static_cast<int>(std::min<std::size_t>(size, INT_MAX)));

    network.resize(read > 0 ? static_cast<std::size_t>(read) : 0);
    return network;
}

void x::security::Session::close(void)
{
    if (this->_impl->closed) return;
    if (this->_impl->established) (void)::SSL_shutdown(this->_impl->ssl);
    this->_impl->closed = true;
    ::ERR_clear_error();
}

_nodiscard bool x::security::Session::established(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->established;
}

_nodiscard const std::string& x::security::Session::error(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (impl is private to this file)
{
    return this->_impl->error;
}

_nodiscard x::security::Bytes x::security::Session::peerFingerprint(void) const
{
    X509* peer = ::SSL_get0_peer_certificate(this->_impl->ssl);

    if (!this->_impl->established || !peer) return {};

    unsigned char* der = nullptr;
    const int size = ::i2d_X509(peer, &der);

    if (size <= 0) return {};

    const x::security::Bytes fingerprint = x::security::sha256(std::string_view(reinterpret_cast<const char*>(der), static_cast<std::size_t>(size)));

    OPENSSL_free(der);
    return fingerprint;
}

_nodiscard static std::string pem_of(X509* certificate)
{
    const std::unique_ptr<BIO, decltype(&::BIO_free)> bio{::BIO_new(::BIO_s_mem()), &::BIO_free};
    const char* data = nullptr;

    if (!bio || ::PEM_write_bio_X509(bio.get(), certificate) != 1) return "";

    const long size = ::BIO_get_mem_data(bio.get(), &data);

    return size > 0 ? std::string(data, static_cast<std::size_t>(size)) : std::string();
}

_nodiscard std::vector<std::string> x::security::Session::peerChain(void) const
{
    X509* leaf = ::SSL_get0_peer_certificate(this->_impl->ssl);
    STACK_OF(X509)* sent = ::SSL_get_peer_cert_chain(this->_impl->ssl);
    std::vector<std::string> chain;

    if (!this->_impl->established || !leaf) return chain;
    chain.push_back(pem_of(leaf));

    // A server does not have the leaf in this stack, a client does
    for (int i = 0; i < sk_X509_num(sent); ++i) {
        X509* next = sk_X509_value(sent, i);

        if (::X509_cmp(next, leaf) != 0) chain.push_back(pem_of(next));
    }
    return chain;
}

_nodiscard std::string x::security::Session::group(void) const
{
    if (!this->_impl->established) return "";

    #if OPENSSL_VERSION_NUMBER >= 0x30200000L
        const char* name = ::SSL_get0_group_name(this->_impl->ssl);
    #else
        const char* name = ::SSL_group_to_name(this->_impl->ssl, static_cast<int>(SSL_get_negotiated_group(this->_impl->ssl)));
    #endif

    return name ? name : "";
}

_nodiscard std::string x::security::Session::serverName(void) const
{
    const char* name = ::SSL_get_servername(this->_impl->ssl, TLSEXT_NAMETYPE_host_name);

    return name ? name : "";
}

x::security::Session& x::security::Session::operator=(Session&& other) noexcept = default;

x::security::Session::Session(const x::security::Context& context, std::string_view serverName)
: _impl{std::make_unique<Impl>()}
{
    this->_impl->ssl = ::SSL_new(static_cast<SSL_CTX*>(context.handle()));

    BIO* input = ::BIO_new(::BIO_s_mem());
    BIO* output = ::BIO_new(::BIO_s_mem());

    if (!this->_impl->ssl || !input || !output) _unlikely {
        ::BIO_free(input);
        ::BIO_free(output);
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "No TLS connection");
    }
    this->_impl->input = input;
    this->_impl->output = output;
    ::SSL_set_bio(this->_impl->ssl, input, output);
    if (context.role() == x::security::TlsRole::Server) {
        ::SSL_set_accept_state(this->_impl->ssl);
        return;
    }
    ::SSL_set_connect_state(this->_impl->ssl);
    expect_name(this->_impl->ssl, serverName);
    this->_impl->handshake();
}

x::security::Session::Session(Session&& other) noexcept = default;

x::security::Session::~Session() = default;
