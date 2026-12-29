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
##  @file HostAuth.hpp

File Description:
##  Host side of the pairing messages: challenge, proofs, admission, failures
\**************************************************************/

#ifndef X_SECURITY_HOSTAUTH_H
    #define X_SECURITY_HOSTAUTH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _cold, _nodiscard
    #include "../crypto/random.hpp"         // x::security::random_bytes
    #include "../crypto/bytes.hpp"          // x::security::Bytes
    #include "DeviceRegistry.hpp"           // x::security::DeviceRegistry, Device
    #include "PairingCode.hpp"              // x::security::PairingCode
    #include "transcript.hpp"               // X_NONCE_SIZE
    #include <x/app/settings/access.hpp>    // x::app::Value
    #include <unordered_map>                // std::unordered_map
    #include <string_view>                  // std::string_view
    #include <optional>                     // std::optional
    #include <chrono>                       // std::chrono::seconds
    #include <string>                       // std::string
    #include <mutex>                        // std::mutex

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* ENUM */
// When a local confirmation is needed before a client gets in
enum class Approval {
    Untrusted, // every device not trusted yet
    Always,    // every connection
    Never,     // the code (or the secret of a trusted device) is enough
};

enum class AuthMethod {
    Code,   // the code, sent inside TLS (web clients)
    Proof,  // proof of the code (native clients)
    Device, // proof of the secret of a trusted device
};

// Why a connection was refused: what an application translates, `reason` being the English sentence
enum class AuthRefusal {
    None,   // accepted
    Banned, // the address or the device
    Nonce,  // not the nonces of this connection
    Code,   // wrong or expired code
    Device, // unknown or not trusted: a code is needed
    Method, // unknown way to authenticate
};

//----------------------------------------------------------------//
/* STRUCT */
// One connection, filled from its hello message
struct AuthAttempt {
    x::security::Bytes serverNonce; // HostAuth::nonce()
    x::security::Bytes clientNonce;
    std::string device; // id given by the client, "" = never seen
    std::string address;
};

struct AuthDecision {
    bool accepted = false;
    std::string reason; // why not
    x::security::AuthMethod method = x::security::AuthMethod::Code;
    std::string proof; // hexadecimal proof of the host, for the welcome ("" with the code)
    bool trusted = false; // a trusted device
    bool remember = false; // the client asks for a secret
    x::security::AuthRefusal why = x::security::AuthRefusal::None;
};

struct HostPolicy {
    int maxFailures = 5; // per address, then the code is replaced
    bool ban = true; // and the address is banned
    std::chrono::seconds banDuration{3600};
    x::security::Approval approval = x::security::Approval::Untrusted;
    // From every address, 0 = no limit: wrong codes before the code is replaced, and runs of a PAKE (tryCode)
    // before it is dead until PairingCode::rotate()
    int codeFailures = 5;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * client {"t":"hello", ...} -> host {"t":"challenge","v","nonce","salt","kdf","known", ...}
 * client {"t":"auth","method":"code"|"proof"|"device","code"|"proof","remember"}
 * host   {"t":"welcome","proof","device":{"id","secret"}, ...}
 * The application owns the other keys of the messages and the local approval. Thread safe
*/
class HostAuth {
    private:
        std::string _app;
        x::security::PairingCode& _code;
        x::security::DeviceRegistry& _registry;
        x::security::Bytes _fingerprint; // of the certificate served
        x::security::HostPolicy _policy;
        std::unordered_map<std::string, int> _failures; // <address, count>
        x::security::Bytes _triedSalt; // of the code _codeTries counts
        int _codeTries = 0;
        std::uint64_t _window = 0; // of the code, which _pakeTries counts
        int _pakeTries = 0;
        std::mutex _lock;
        std::mutex _codeLock; // one code checked at a time, taken before _lock

        // ---------- Pre-Function -------- //
        _nodiscard x::security::AuthDecision refuse_(std::string_view address, const x::security::AuthRefusal why, std::string reason);
        void countCodeFailure_(const x::security::Bytes& salt); // of the code tried

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::optional<std::string> refusal(std::string_view address, std::string_view device) const; // banned address or device, nullopt: may go on
        _nodiscard x::app::Value challenge(const x::security::AuthAttempt& attempt, const int version) const; // the application adds "host", "version"
        _nodiscard x::security::AuthDecision verify(const x::security::AuthAttempt& attempt, const x::app::Value& message); // a used code is replaced
        // The code of a PAKE run (Pake.hpp): counted as a try of the address and of the code before it is given, as
        // the answer of the host tells whether the guess was right. nullopt: refusal() tells a ban, otherwise the
        // tries are spent: the user has to ask for a code (PairingCode::rotate)
        _nodiscard std::optional<x::security::CodeTry> tryCode(const x::security::AuthAttempt& attempt);
        // After PakeHost::confirm: the code is used. Not accepted when another client used it, or it expired
        _nodiscard x::security::AuthDecision useCode(const x::security::AuthAttempt& attempt, const x::security::CodeTry& tried, const bool remember);
        // The device is recorded (id given when new, secret when asked): the "device" key of the welcome, null when unchanged
        _nodiscard x::app::Value admit(const x::security::AuthDecision& decision, x::security::Device& device);
        _nodiscard bool needsApproval(const x::security::AuthDecision& decision) const;
        void configure(const x::security::HostPolicy& policy);

        // ------------ Function ---------- //
        /* nonce */
        _nodiscard static inline x::security::Bytes nonce(void) {return x::security::random_bytes(X_NONCE_SIZE);};

        // ---------- Constructor --------- //
        HostAuth(std::string app, x::security::PairingCode& code, x::security::DeviceRegistry& registry, x::security::Bytes fingerprint, const x::security::HostPolicy& policy = {});
};

} // namespace end

#endif /* X_SECURITY_HOSTAUTH_H */
