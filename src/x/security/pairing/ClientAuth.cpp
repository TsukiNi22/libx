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
##  @file ClientAuth.cpp

File Description:
##  Client side of the pairing messages: answer to the challenge, check of the host
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/transcript.hpp"
#include "x/security/pairing/ClientAuth.hpp"
#include "x/security/crypto/random.hpp"
#include "x/security/pairing/code.hpp"
#include "x/app/settings/access.hpp"

_cold _nodiscard std::optional<x::app::Value> x::security::ClientAuth::answer(const x::app::Value& challenge, std::string_view code, std::string_view secretHex, const bool remember)
{
    const std::optional<x::security::Bytes> serverNonce = x::security::from_base64(x::app::string_member(challenge, "nonce"));
    const std::optional<x::security::Bytes> salt = x::security::from_base64(x::app::string_member(challenge, "salt"));
    const bool known = challenge.is_object() && challenge.contains("known") && challenge["known"].is_boolean() && challenge["known"].get<bool>();

    this->_expected.clear();
    if (!serverNonce || serverNonce->size() != X_NONCE_SIZE) return std::nullopt;

    // A proof of 6 digits lets a false host find them offline: such a code goes through a PAKE (Pake.hpp)
    const std::string typed = x::security::normalize_code(code);

    if (typed.size() == 6 && typed.find_first_not_of("0123456789") == std::string::npos) return std::nullopt;

    x::security::Bytes key;
    std::string method;

    if (!code.empty()) {
        if (!salt || salt->size() < 8 || salt->size() > 64) return std::nullopt;
        key = x::security::argon2id(typed, *salt, this->_cost);
        method = "proof";
    } else if (known) {
        key = x::security::from_hex(secretHex).value_or("");
        if (key.empty()) return std::nullopt;
        method = "device";
    } else {
        return std::nullopt;
    }

    const x::security::Bytes client = x::security::auth_transcript(this->_app, *serverNonce, this->_nonce, this->_fingerprint, x::security::Side::Client);
    const x::security::Bytes server = x::security::auth_transcript(this->_app, *serverNonce, this->_nonce, this->_fingerprint, x::security::Side::Server);
    const x::app::Value message = {
        {"t", "auth"},
        {"method", method},
        {"proof", x::security::to_hex(x::security::hmac_sha256(key, client))},
        {"remember", remember},
    };

    this->_expected = x::security::hmac_sha256(key, server);
    return std::optional<x::app::Value>{std::in_place, message}; // a plain return of a const value: ambiguous for Clang 23
}

_nodiscard bool x::security::ClientAuth::verify(const x::app::Value& welcome) const
{
    const std::optional<x::security::Bytes> proof = x::security::from_hex(x::app::string_member(welcome, "proof"));

    return proof && x::security::constant_equal(*proof, this->_expected);
}

x::security::ClientAuth::ClientAuth(std::string app, x::security::Bytes fingerprint, const x::security::Argon2Cost& cost)
: _app{std::move(app)}, _fingerprint{std::move(fingerprint)}, _nonce{x::security::random_bytes(X_NONCE_SIZE)}, _cost{cost}
{
    /* Nothing */
}
