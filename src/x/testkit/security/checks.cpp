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
##  @file checks.cpp

File Description:
##  Security checks of a test: private files, secrets in texts, TLS refusals
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/security/checks.hpp"
#include "x/security/crypto/bytes.hpp"
#include <openssl/ssl.h>
#include <algorithm>
#include <cctype>
#include <memory>
#include <array>

// Bytes waiting in a memory BIO
_nodiscard static std::string drain(BIO* bio)
{
    std::string bytes;
    std::array<char, 4096> chunk{};

    while (true) {
        const int size = ::BIO_read(bio, chunk.data(), static_cast<int>(chunk.size()));

        if (size <= 0) return bytes;
        bytes.append(chunk.data(), static_cast<std::size_t>(size));
    }
}

_nodiscard std::vector<std::size_t> x::testkit::leaked_secrets(std::string_view text, const std::vector<std::string>& secrets)
{
    std::vector<std::size_t> found;

    for (std::size_t i = 0; i < secrets.size(); ++i) {
        if (secrets[i].empty()) continue;

        const std::string hex = x::security::to_hex(secrets[i]);
        std::string upper = hex;

        std::transform(upper.begin(), upper.end(), upper.begin(), [](const char c) {return static_cast<char>(std::toupper(static_cast<unsigned char>(c)));});

        const bool leaked = text.find(secrets[i]) != std::string_view::npos || text.find(hex) != std::string_view::npos
            || text.find(upper) != std::string_view::npos || text.find(x::security::to_base64(secrets[i])) != std::string_view::npos;

        if (leaked) found.push_back(i);
    }
    return found;
}

_nodiscard bool x::testkit::handshake(x::security::Session& client, x::security::Session& server)
{
    std::string plain;

    // A few flights are enough: stops once neither side has bytes to say
    for (int i = 0; i < 16; ++i) {
        const std::string fromClient = client.take();

        if (!fromClient.empty()) (void)server.feed(fromClient, plain);

        const std::string fromServer = server.take();

        if (!fromServer.empty()) (void)client.feed(fromServer, plain);
        if (fromClient.empty() && fromServer.empty()) break;
    }
    return client.established() && server.established();
}

_nodiscard bool x::testkit::accepts_old_tls(const x::security::Context& server)
{
    const std::unique_ptr<SSL_CTX, decltype(&::SSL_CTX_free)> context{::SSL_CTX_new(::TLS_client_method()), &::SSL_CTX_free};

    if (!context || SSL_CTX_set_max_proto_version(context.get(), TLS1_2_VERSION) != 1) return false;

    const std::unique_ptr<SSL, decltype(&::SSL_free)> client{::SSL_new(context.get()), &::SSL_free};

    if (!client) return false;

    BIO* input = ::BIO_new(::BIO_s_mem()); // owned by the SSL
    BIO* output = ::BIO_new(::BIO_s_mem());
    x::security::Session session(server);
    std::string plain;

    ::SSL_set_bio(client.get(), input, output);
    ::SSL_set_connect_state(client.get());
    for (int i = 0; i < 16; ++i) {
        (void)::SSL_do_handshake(client.get());

        const std::string fromClient = drain(output);

        if (!fromClient.empty()) (void)session.feed(fromClient, plain);

        const std::string fromServer = session.take();

        if (!fromServer.empty()) (void)::BIO_write(input, fromServer.data(), static_cast<int>(fromServer.size()));
        if (fromClient.empty() && fromServer.empty()) break;
    }
    return ::SSL_is_init_finished(client.get()) == 1;
}

_nodiscard const x::security::Identity& x::testkit::test_identity(void)
{
    static const x::security::Identity identity = [] {
        x::security::CertificateOptions options;

        options.app = "libx-test";
        return x::security::generate_identity(options);
    }();

    return identity;
}
