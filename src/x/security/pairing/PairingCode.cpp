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
##  @file PairingCode.cpp

File Description:
##  Rotating one-time pairing code shown on the host
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/PairingCode.hpp"
#include "x/security/crypto/random.hpp"
#include "x/security/pairing/code.hpp"
#include <algorithm>

void x::security::PairingCode::renew_(const bool window)
{
    std::function<void(const std::string&)> listener;
    std::string shown;

    {
        const std::lock_guard lock(this->_lock);

        if (window) ++this->_window;
        if (this->_kind == x::security::CodeKind::Digits) {
            this->_code = x::security::normalize_code(x::security::random_digits(this->_length));
        } else {
            // 6 digits are the shape of a PAKE code, which ClientAuth refuses to prove
            do this->_code = x::security::normalize_code(x::security::random_code(this->_length));
            while (this->_code.size() == 6 && this->_code.find_first_not_of("0123456789") == std::string::npos);
        }
        this->_salt = x::security::random_bytes(16);
        this->_key = x::security::argon2id(this->_code, this->_salt, this->_cost);
        this->_expires = this->_now() + this->_lifetime;
        listener = this->_listener;
        shown = x::security::group_code(this->_code);
    }
    if (listener) listener(shown); // outside the lock: it may read the code back
}

void x::security::PairingCode::configure(const std::size_t length, const std::chrono::seconds lifetime, const x::security::CodeKind kind)
{
    {
        const std::lock_guard lock(this->_lock);

        this->_length = std::clamp<std::size_t>(length, 6, 32);
        this->_lifetime = std::max(lifetime, std::chrono::seconds(0));
        this->_kind = kind;
    }
    this->rotate();
}

bool x::security::PairingCode::refresh(void)
{
    {
        const std::lock_guard lock(this->_lock);

        if (this->_lifetime.count() == 0 || this->_now() < this->_expires) return false;
    }
    this->replace();
    return true;
}

_cold _nodiscard bool x::security::PairingCode::checkPlain(std::string_view code)
{
    // Over 128 characters there is nothing to normalize
    if (code.size() > 128) return false;
    (void)this->refresh();

    const std::lock_guard lock(this->_lock);

    return this->_kind != x::security::CodeKind::Digits && x::security::constant_equal(x::security::normalize_code(code), this->_code);
}

_cold _nodiscard bool x::security::PairingCode::checkProof(std::string_view transcript, std::string_view proof)
{
    (void)this->refresh();

    const std::lock_guard lock(this->_lock);

    return this->_kind != x::security::CodeKind::Digits && x::security::constant_equal(x::security::hmac_sha256(this->_key, transcript), proof);
}

_cold _nodiscard x::security::Bytes x::security::PairingCode::serverProof(std::string_view transcript)
{
    const std::lock_guard lock(this->_lock);

    if (this->_kind == x::security::CodeKind::Digits) return {};
    return x::security::hmac_sha256(this->_key, transcript);
}

_nodiscard std::string x::security::PairingCode::display(void) const
{
    const std::lock_guard lock(this->_lock);

    return x::security::group_code(this->_code);
}

_nodiscard x::security::CodeTry x::security::PairingCode::current(void) const
{
    const std::lock_guard lock(this->_lock);

    return {x::security::group_code(this->_code), this->_salt, this->_window};
}

_nodiscard x::security::Bytes x::security::PairingCode::salt(void) const
{
    const std::lock_guard lock(this->_lock);

    return this->_salt;
}

_nodiscard int x::security::PairingCode::secondsLeft(void) const
{
    const std::lock_guard lock(this->_lock);

    if (this->_lifetime.count() == 0) return -1;

    const std::chrono::seconds left = std::chrono::duration_cast<std::chrono::seconds>(this->_expires - this->_now());

    return static_cast<int>(std::max<std::chrono::seconds::rep>(left.count(), 0));
}

void x::security::PairingCode::setListener(std::function<void(const std::string&)> listener)
{
    const std::lock_guard lock(this->_lock);

    this->_listener = std::move(listener);
}

x::security::PairingCode::PairingCode(const std::size_t length, const std::chrono::seconds lifetime, const x::security::Argon2Cost& cost, x::security::Clock now)
: _cost{cost}, _now{std::move(now)}
{
    this->configure(length, lifetime);
}
