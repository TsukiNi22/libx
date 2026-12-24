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
##  @file Pake.cpp

File Description:
##  Pairing with a short code: SPAKE2+ (RFC 9383, P-256, SHA-256) of the vendored Botan
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/Pake.hpp"
#include "x/security/crypto/hash.hpp"
#include "botan/botan_all.h"
#include <span>

//----------------------------------------------------------------//
/* FUNCTION */
_nodiscard static std::span<const std::uint8_t> bytes_of(std::string_view data)
{
    return {reinterpret_cast<const std::uint8_t *>(data.data()), data.size()};
}

template<typename Container>
_nodiscard static x::security::Bytes text_of(const Container& data)
{
    return {data.begin(), data.end()};
}

// A typed 6-digit code without its separators, anything else (a passphrase) byte for byte
_nodiscard static std::string secret_of(std::string_view code)
{
    std::string digits;

    for (const char character: code) {
        if (character >= '0' && character <= '9') digits += character;
        else if (character != '-' && character != ' ') return std::string{code};
    }
    return digits.size() == 6 ? digits : std::string{code};
}

static void scrub(std::string& secret)
{
    Botan::secure_scrub_memory(secret.data(), secret.size());
    secret.clear();
}

// The step of Botan which failed: a wrong confirmation is a wrong code, anything else is not a message of it
template<typename Step>
_nodiscard static x::security::PakeError run(const Step& step)
{
    try {
        step();
    } catch (const Botan::Invalid_Authentication_Tag&) {
        return x::security::PakeError::WrongCode;
    } catch (const Botan::Exception&) {
        return x::security::PakeError::BadMessage;
    }
    return x::security::PakeError::None;
}

//----------------------------------------------------------------//
/* STRUCT */
struct x::security::PakeClient::State {
    std::string code;
    x::security::PakeBinding binding;
    Botan::System_RNG random;
    std::optional<Botan::SPAKE2p::ProverContext> context; // between start() and finish()
    x::security::Bytes key;
    x::security::PakeError error = x::security::PakeError::None;
    bool started = false;
};

struct x::security::PakeHost::State {
    std::string code;
    x::security::PakeBinding binding;
    Botan::System_RNG random;
    std::optional<Botan::SPAKE2p::VerifierContext> context; // between answer() and confirm()
    x::security::Bytes key;
    x::security::PakeError error = x::security::PakeError::None;
    bool answered = false;
};

//----------------------------------------------------------------//
/* CLIENT */
_cold _nodiscard x::security::Bytes x::security::PakeClient::start(void)
{
    State& state = *this->_state;
    x::security::Bytes message;

    if (state.started) {
        state.error = x::security::PakeError::Order;
        state.context.reset();
        return message;
    }
    state.started = true;
    state.error = run([&state, &message] {
        const Botan::SPAKE2p::SystemParameters parameters = Botan::SPAKE2p::SystemParameters::rfc9383_p256_sha256();
        const x::security::Bytes salt = x::security::sha256(state.binding.context); // of this run: nothing to precompute
        const Botan::SPAKE2p::ProverSecret secret = Botan::SPAKE2p::ProverSecret::from_password(parameters, state.code,
            bytes_of(state.binding.client), bytes_of(state.binding.host), bytes_of(salt));

        state.context.emplace(parameters, secret, bytes_of(state.binding.client), bytes_of(state.binding.host), bytes_of(state.binding.context));
        message = text_of(state.context->generate_message(state.random));
    });
    scrub(state.code);
    return message;
}

_cold _nodiscard std::optional<x::security::Bytes> x::security::PakeClient::finish(std::string_view answer)
{
    State& state = *this->_state;
    x::security::Bytes confirmation;

    if (!state.context) {
        if (state.error == x::security::PakeError::None) state.error = x::security::PakeError::Order;
        return std::nullopt;
    }
    state.error = run([&state, &confirmation, answer] {
        confirmation = text_of(state.context->process_message(bytes_of(answer), state.random));
        state.key = text_of(state.context->shared_secret());
    });
    state.context.reset(); // one answer for one run
    if (state.error != x::security::PakeError::None) return std::nullopt;
    return confirmation;
}

_nodiscard x::security::Bytes x::security::PakeClient::key(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (State is private to this file)
{
    return this->_state->key;
}

_nodiscard x::security::PakeError x::security::PakeClient::error(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (State is private to this file)
{
    return this->_state->error;
}

x::security::PakeClient::PakeClient(std::string_view code, const x::security::PakeBinding& binding)
: _state{std::make_unique<State>()}
{
    this->_state->code = secret_of(code);
    this->_state->binding = binding;
}

x::security::PakeClient::PakeClient(x::security::PakeClient&& other) noexcept = default;

x::security::PakeClient::~PakeClient(void)
{
    if (!this->_state) return; // moved
    scrub(this->_state->code);
    scrub(this->_state->key);
}

//----------------------------------------------------------------//
/* HOST */
_cold _nodiscard std::optional<x::security::Bytes> x::security::PakeHost::answer(std::string_view first)
{
    State& state = *this->_state;
    x::security::Bytes message;

    if (state.answered) {
        state.error = x::security::PakeError::Order;
        state.context.reset();
        return std::nullopt;
    }
    state.answered = true;
    state.error = run([&state, &message, first] {
        const Botan::SPAKE2p::SystemParameters parameters = Botan::SPAKE2p::SystemParameters::rfc9383_p256_sha256();
        const x::security::Bytes salt = x::security::sha256(state.binding.context);
        const Botan::SPAKE2p::RegistrationRecord record = Botan::SPAKE2p::RegistrationRecord::from_password(parameters, state.code,
            bytes_of(state.binding.client), bytes_of(state.binding.host), bytes_of(salt), state.random);

        state.context.emplace(parameters, record, bytes_of(state.binding.client), bytes_of(state.binding.host), bytes_of(state.binding.context));
        message = text_of(state.context->process_message(bytes_of(first), state.random));
    });
    scrub(state.code);
    if (state.error == x::security::PakeError::None) return message;
    state.context.reset();
    return std::nullopt;
}

_cold _nodiscard bool x::security::PakeHost::confirm(std::string_view confirmation)
{
    State& state = *this->_state;

    if (!state.context) {
        if (state.error == x::security::PakeError::None) state.error = x::security::PakeError::Order;
        return false;
    }
    state.error = run([&state, confirmation] {
        state.context->verify_confirmation(bytes_of(confirmation));
        state.key = text_of(state.context->shared_secret());
    });
    state.context.reset();
    return state.error == x::security::PakeError::None;
}

_nodiscard x::security::Bytes x::security::PakeHost::key(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (State is private to this file)
{
    return this->_state->key;
}

_nodiscard x::security::PakeError x::security::PakeHost::error(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (State is private to this file)
{
    return this->_state->error;
}

x::security::PakeHost::PakeHost(std::string_view code, const x::security::PakeBinding& binding)
: _state{std::make_unique<State>()}
{
    this->_state->code = secret_of(code);
    this->_state->binding = binding;
}

x::security::PakeHost::PakeHost(x::security::PakeHost&& other) noexcept = default;

x::security::PakeHost::~PakeHost(void)
{
    if (!this->_state) return; // moved
    scrub(this->_state->code);
    scrub(this->_state->key);
}

//----------------------------------------------------------------//
/* TEXT */
_nodiscard std::string_view x::security::pake_error_text(const x::security::PakeError error)
{
    switch (error) {
        case x::security::PakeError::WrongCode:
            return "Wrong code";
        case x::security::PakeError::BadMessage:
            return "Invalid pairing message";
        case x::security::PakeError::Order:
            return "Pairing step out of order";
        case x::security::PakeError::None:
            return "";
    }
    return "";
}
