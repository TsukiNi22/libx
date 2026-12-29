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
##  @file HostAuth.cpp

File Description:
##  Host side of the pairing messages: challenge, proofs, admission, failures
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/transcript.hpp"
#include "x/security/pairing/HostAuth.hpp"
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/app/settings/access.hpp"
#include "x/app/system.hpp"
#include <cstdio>
#include <ctime>

//----------------------------------------------------------------//
/* DEFINE */
#define X_FAILURE_ADDRESSES 4096 // addresses counted at most: the memory of a flood stays bounded

_nodiscard static std::string clock_text(const std::int64_t milliseconds)
{
    const std::tm time = x::app::local_time(static_cast<std::time_t>(milliseconds / 1000));
    char text[8];

    (void)std::snprintf(text, sizeof(text), "%02d:%02d", time.tm_hour, time.tm_min);
    return text;
}

_nodiscard std::optional<std::string> x::security::HostAuth::refusal(std::string_view address, std::string_view device) const
{
    const std::optional<x::security::AddressBan> ban = this->_registry.addressBan(address);

    if (ban) {
        const std::string until = ban->until == 0 ? "a local unban on the computer" : clock_text(ban->until);

        return "This address is banned from this host until " + until + " (" + ban->reason + ")";
    }

    const std::optional<x::security::Device> known = this->_registry.find(device);

    if (known && known->banned) return "This device is banned from this host (" + known->banReason + ")";
    return std::nullopt;
}

_nodiscard x::app::Value x::security::HostAuth::challenge(const x::security::AuthAttempt& attempt, const int version) const
{
    const std::optional<x::security::Device> device = this->_registry.find(attempt.device);
    const x::security::Argon2Cost cost;

    (void)this->_code.refresh();
    return {
        {"t", "challenge"},
        {"v", version},
        {"nonce", x::security::to_base64(attempt.serverNonce)},
        {"salt", x::security::to_base64(this->_code.salt())},
        {"kdf", {{"alg", "argon2id"}, {"m", cost.memory}, {"t", cost.iterations}, {"p", cost.lanes}}},
        {"known", device && device->trusted && !device->secret.empty()},
    };
}

_nodiscard x::security::AuthDecision x::security::HostAuth::refuse_(std::string_view address, const x::security::AuthRefusal why, std::string reason)
{
    x::security::AuthDecision decision;
    bool flooded = false;

    decision.reason = std::move(reason);
    decision.why = why;
    {
        const std::lock_guard lock(this->_lock);
        const std::string plain(x::security::plain_address(address));

        if (this->_failures.size() >= X_FAILURE_ADDRESSES && !this->_failures.contains(plain)) this->_failures.clear();
        if (++this->_failures[plain] >= this->_policy.maxFailures) {
            this->_failures.erase(plain);
            flooded = true;
        }
    }
    if (!flooded) return decision;
    if (this->_policy.ban) this->_registry.banAddress(address, "Too many failed authentications", this->_policy.banDuration);
    this->_code.replace();
    return decision;
}

void x::security::HostAuth::countCodeFailure_(const x::security::Bytes& salt)
{
    {
        const std::lock_guard lock(this->_lock);

        // A new salt is a new code: nothing was tried on it
        if (salt != this->_triedSalt) {
            this->_triedSalt = salt;
            this->_codeTries = 0;
        }
        if (this->_policy.codeFailures <= 0 || ++this->_codeTries < this->_policy.codeFailures) return;
        this->_codeTries = 0;
    }
    if (this->_code.salt() == salt) this->_code.replace(); // unless the count of the address did it
}

_nodiscard x::security::AuthDecision x::security::HostAuth::verify(const x::security::AuthAttempt& attempt, const x::app::Value& message)
{
    const std::string method = x::app::string_member(message, "method");
    const std::string proof = x::app::string_member(message, "proof");
    const bool remember = message.is_object() && message.contains("remember") && message["remember"].is_boolean() && message["remember"].get<bool>();
    const x::security::Bytes client = x::security::auth_transcript(this->_app, attempt.serverNonce, attempt.clientNonce, this->_fingerprint, x::security::Side::Client);
    const x::security::Bytes server = x::security::auth_transcript(this->_app, attempt.serverNonce, attempt.clientNonce, this->_fingerprint, x::security::Side::Server);
    const std::optional<x::security::Device> device = this->_registry.find(attempt.device);
    x::security::AuthDecision decision;

    decision.remember = remember;
    if (const std::optional<std::string> banned = this->refusal(attempt.address, attempt.device)) {
        decision.reason = *banned;
        decision.why = x::security::AuthRefusal::Banned;
        return decision;
    }

    // Both sides sent a fresh nonce: an old proof never fits
    if (attempt.serverNonce.size() != X_NONCE_SIZE || attempt.clientNonce.size() != X_NONCE_SIZE) return this->refuse_(attempt.address, x::security::AuthRefusal::Nonce, "Bad nonce");
    if (method == "code" || method == "proof") {
        const std::lock_guard checking(this->_codeLock); // a code admits one client, even with tries at the same time
        const bool plain = method == "code";

        (void)this->_code.refresh(); // before salt(): the code counted is the code checked

        const x::security::Bytes salt = this->_code.salt();
        const bool known = plain ? this->_code.checkPlain(x::app::string_member(message, "code")) : this->_code.checkProof(client, x::security::from_hex(proof).value_or(""));

        if (!known) {
            decision = this->refuse_(attempt.address, x::security::AuthRefusal::Code, "Wrong or expired code");
            this->countCodeFailure_(salt);
            return decision;
        }
        decision.method = plain ? x::security::AuthMethod::Code : x::security::AuthMethod::Proof;
        if (!plain) decision.proof = x::security::to_hex(this->_code.serverProof(server));
        this->_code.rotate();
    } else if (method == "device") {
        const bool usable = device && device->trusted && !device->secret.empty();

        if (!usable || !x::security::constant_equal(x::security::hmac_sha256(device->secret, client), x::security::from_hex(proof).value_or(""))) {
            return this->refuse_(attempt.address, x::security::AuthRefusal::Device, "Unknown or untrusted device: use a code");
        }
        decision.method = x::security::AuthMethod::Device;
        decision.proof = x::security::to_hex(x::security::hmac_sha256(device->secret, server));
    } else {
        return this->refuse_(attempt.address, x::security::AuthRefusal::Method, "Unknown authentication method");
    }
    decision.accepted = true;
    decision.trusted = method == "device" && device && device->trusted;

    // A trusted device that lost its secret gets a new one
    if (method != "device" && device && device->trusted && !device->banned && device->secret.empty()) decision.remember = true;

    const std::lock_guard lock(this->_lock);

    this->_failures.erase(std::string(x::security::plain_address(attempt.address)));
    return decision;
}

_nodiscard std::optional<x::security::CodeTry> x::security::HostAuth::tryCode(const x::security::AuthAttempt& attempt)
{
    if (this->refusal(attempt.address, attempt.device)) return std::nullopt;

    const std::lock_guard checking(this->_codeLock);
    const std::string address(x::security::plain_address(attempt.address));
    bool flooded = false;

    (void)this->_code.refresh();
    {
        const std::lock_guard lock(this->_lock);

        if (this->_failures.size() >= X_FAILURE_ADDRESSES && !this->_failures.contains(address)) this->_failures.clear();
        flooded = ++this->_failures[address] > this->_policy.maxFailures;
        if (flooded) this->_failures.erase(address);
    }
    if (flooded) {
        if (this->_policy.ban) this->_registry.banAddress(attempt.address, "Too many failed authentications", this->_policy.banDuration);
        this->_code.replace();
        return std::nullopt;
    }

    const x::security::CodeTry tried = this->_code.current();
    const std::lock_guard lock(this->_lock);

    // Counted by window: neither an expiry nor a replaced code gives tries back
    if (tried.window != this->_window) {
        this->_window = tried.window;
        this->_pakeTries = 0;
    }
    if (this->_policy.codeFailures > 0 && this->_pakeTries >= this->_policy.codeFailures) return std::nullopt;
    ++this->_pakeTries;
    return tried;
}

_nodiscard x::security::AuthDecision x::security::HostAuth::useCode(const x::security::AuthAttempt& attempt, const x::security::CodeTry& tried, const bool remember)
{
    const std::optional<x::security::Device> device = this->_registry.find(attempt.device);
    x::security::AuthDecision decision;

    if (const std::optional<std::string> banned = this->refusal(attempt.address, attempt.device)) {
        decision.reason = *banned;
        decision.why = x::security::AuthRefusal::Banned;
        return decision;
    }

    const std::lock_guard checking(this->_codeLock); // a code admits one client

    (void)this->_code.refresh();
    if (this->_code.salt() != tried.salt) {
        decision.reason = "Wrong or expired code";
        decision.why = x::security::AuthRefusal::Code;
        return decision;
    }
    this->_code.rotate();
    decision.accepted = true;
    // A trusted device that lost its secret gets a new one
    decision.remember = remember || (device && device->trusted && !device->banned && device->secret.empty());

    const std::lock_guard lock(this->_lock);

    this->_failures.erase(std::string(x::security::plain_address(attempt.address)));
    return decision;
}

_nodiscard x::app::Value x::security::HostAuth::admit(const x::security::AuthDecision& decision, x::security::Device& device)
{
    const std::optional<x::security::Device> known = this->_registry.find(device.id);
    const std::int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    x::app::Value result;
    x::security::Approval approval;

    if (!decision.accepted) return result;
    {
        const std::lock_guard lock(this->_lock);

        approval = this->_policy.approval;
    }

    x::security::Device record = known.value_or(x::security::Device{});

    if (!known) {
        record.id = x::security::random_id(12);
        record.since = now;
    }
    if (decision.method != x::security::AuthMethod::Device && approval != x::security::Approval::Never && record.trusted) {
        record.trusted = false;
        record.secret.clear();
    }
    record.name = device.name;
    record.kind = device.kind;
    record.os = device.os;
    record.address = x::security::plain_address(device.address);
    record.seen = now;
    ++record.sessions;
    if (decision.remember && record.secret.empty()) {
        record.secret = x::security::random_bytes(32);
        record.trusted = record.trusted || approval == x::security::Approval::Never;
        result = {{"id", record.id}, {"secret", x::security::to_hex(record.secret)}};
    } else if (!known) {
        result = {{"id", record.id}};
    }
    this->_registry.upsert(record);
    device = std::move(record);
    return result;
}

_nodiscard bool x::security::HostAuth::needsApproval(const x::security::AuthDecision& decision) const
{
    if (this->_policy.approval == x::security::Approval::Never) return false;
    return this->_policy.approval == x::security::Approval::Always || !decision.trusted;
}

void x::security::HostAuth::configure(const x::security::HostPolicy& policy)
{
    const std::lock_guard lock(this->_lock);

    this->_policy = policy;
}

x::security::HostAuth::HostAuth(std::string app, x::security::PairingCode& code, x::security::DeviceRegistry& registry, x::security::Bytes fingerprint, const x::security::HostPolicy& policy)
: _app{std::move(app)}, _code{code}, _registry{registry}, _fingerprint{std::move(fingerprint)}, _policy{policy}
{
    /* Nothing */
}
