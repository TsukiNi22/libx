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
##  @file PairingCode.hpp

File Description:
##  Rotating one-time pairing code shown on the host
\**************************************************************/

#ifndef X_SECURITY_PAIRINGCODE_H
    #define X_SECURITY_PAIRINGCODE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _cold, _nodiscard
    #include "../crypto/bytes.hpp"  // x::security::Bytes
    #include "../crypto/hash.hpp"   // x::security::Argon2Cost
    #include <string_view>          // std::string_view
    #include <functional>           // std::function
    #include <chrono>               // std::chrono::system_clock, std::chrono::seconds
    #include <string>               // std::string
    #include <mutex>                // std::recursive_mutex

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Clock = std::function<std::chrono::system_clock::time_point(void)>;

//----------------------------------------------------------------//
/* CLASS */

/*
 * One code at a time, with its salt. An expired code is replaced before any check: no timer needed,
 * an application showing the code calls refresh() now and then. Thread safe
*/
class PairingCode {
    private:
        std::string _code; // normalized (no separators)
        x::security::Bytes _salt; // of the current code, 16 bytes, sent in the challenge
        x::security::Bytes _key; // argon2id(code, salt), computed once per code
        std::size_t _length = 9; // characters
        std::chrono::seconds _lifetime{300}; // 0 = only rotated after use
        std::chrono::system_clock::time_point _expires;
        x::security::Argon2Cost _cost;
        x::security::Clock _now;
        std::function<void(const std::string&)> _listener; // new code shown
        mutable std::recursive_mutex _lock;

    public:
        // ---------- Pre-Function -------- //
        void rotate(void); // new code and salt
        void configure(const std::size_t length, const std::chrono::seconds lifetime); // length bounded to [6, 32], rotates
        bool refresh(void); // true: the code was expired, a new one is there
        _cold _nodiscard bool checkPlain(std::string_view code); // code sent inside TLS (web clients)
        _cold _nodiscard bool checkProof(std::string_view transcript, std::string_view proof); // HMAC(argon2id(code), transcript)
        _cold _nodiscard x::security::Bytes serverProof(std::string_view transcript); // the host knows the code too (before rotate) (only!)
        _nodiscard std::string display(void) const; // "K7F-29Q-XM4"
        _nodiscard x::security::Bytes salt(void) const;
        _nodiscard int secondsLeft(void) const; // -1 = no expiry
        void setListener(std::function<void(const std::string&)> listener); // called with the new code

        // ---------- Constructor --------- //
        explicit PairingCode(const std::size_t length = 9, const std::chrono::seconds lifetime = std::chrono::seconds(300), const x::security::Argon2Cost& cost = {}, x::security::Clock now = std::chrono::system_clock::now);
};

} // namespace end

#endif /* X_SECURITY_PAIRINGCODE_H */
