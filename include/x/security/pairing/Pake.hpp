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
##  @file Pake.hpp

File Description:
##  Pairing with a short code: SPAKE2+ (RFC 9383, P-256, SHA-256) of the vendored Botan
\**************************************************************/

#ifndef X_SECURITY_PAKE_H
    #define X_SECURITY_PAKE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _cold, _nodiscard
    #include "../crypto/bytes.hpp"  // x::security::Bytes
    #include <string_view>          // std::string_view
    #include <optional>             // std::optional
    #include <memory>               // std::unique_ptr
    #include <string>               // std::string

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class PakeError {
    None,
    WrongCode,  // the other side has another code, or another binding
    BadMessage, // not a message of this exchange
    Order,      // called twice, or before the step it needs
};

//----------------------------------------------------------------//
/* STRUCT */
// What a run is bound to, the same on both sides
struct PakeBinding {
    x::security::Bytes context; // protocol label and version, method, certificate fingerprint(s), wanted rights
    std::string client; // id of the side which types the code
    std::string host; // id of the side which shows it
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * client start()            -> host   share
 * host   answer(share)      -> client share + confirmation
 * client finish(answer)     -> host   confirmation
 * host   confirm(confirmation)
 * One object per run, never used again after a failure
 *
 * Secret: a 6-digit code (only digits, '-' and spaces) is compared without its separators; anything else, a
 * passphrase, byte for byte: no trim, no case folding, no Unicode normalisation (the caller does the same on both sides)
 *
 * Context: what both sides must agree on, written in the same order. Nonces are not needed: each run draws new
 * ephemeral shares which are in the transcript, so no key or confirmation repeats and no message can be replayed
*/
class PakeClient {
    private:
        struct State;

        std::unique_ptr<State> _state;

    public:
        // ---------- Pre-Function -------- //
        _cold _nodiscard x::security::Bytes start(void); // first message, "": see error()
        _cold _nodiscard std::optional<x::security::Bytes> finish(std::string_view answer); // the host knows the code: what to send back
        _nodiscard x::security::Bytes key(void) const; // 32 bytes shared with the host, "" before finish()
        _nodiscard x::security::PakeError error(void) const;

        // ---------- Constructor --------- //
        PakeClient(std::string_view code, const x::security::PakeBinding& binding);
        PakeClient(x::security::PakeClient&& other) noexcept;

        // ---------- Destructor ---------- //
        ~PakeClient(void);
};

/*
 * answer() already tells the other side whether its guess was right, a confirmation which never comes
 * included: every answer is one try of the code, counted before it (HostAuth::tryCode)
*/
class PakeHost {
    private:
        struct State;

        std::unique_ptr<State> _state;

    public:
        // ---------- Pre-Function -------- //
        _cold _nodiscard std::optional<x::security::Bytes> answer(std::string_view first); // to the start() of the client
        _cold _nodiscard bool confirm(std::string_view confirmation); // true: the client knows the code
        _nodiscard x::security::Bytes key(void) const; // 32 bytes shared with the client, "" before confirm()
        _nodiscard x::security::PakeError error(void) const;

        // ---------- Constructor --------- //
        PakeHost(std::string_view code, const x::security::PakeBinding& binding);
        PakeHost(x::security::PakeHost&& other) noexcept;

        // ---------- Destructor ---------- //
        ~PakeHost(void);
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string_view pake_error_text(const x::security::PakeError error);

} // namespace end

#endif /* X_SECURITY_PAKE_H */
