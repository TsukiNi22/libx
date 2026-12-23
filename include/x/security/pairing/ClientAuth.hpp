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
##  @file ClientAuth.hpp

File Description:
##  Client side of the pairing messages: answer to the challenge, check of the host
\**************************************************************/

#ifndef X_SECURITY_CLIENTAUTH_H
    #define X_SECURITY_CLIENTAUTH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _cold, _nodiscard
    #include "../crypto/bytes.hpp"          // x::security::Bytes
    #include "../crypto/hash.hpp"           // x::security::Argon2Cost
    #include <x/app/settings/access.hpp>    // x::app::Value
    #include <string_view>                  // std::string_view
    #include <optional>                     // std::optional
    #include <string>                       // std::string

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* CLASS */

class ClientAuth {
    private:
        std::string _app;
        x::security::Bytes _fingerprint; // of the certificate seen on this connection
        x::security::Bytes _nonce; // sent in the hello
        x::security::Bytes _expected; // proof the host must give
        x::security::Argon2Cost _cost;

    public:
        // ---------- Pre-Function -------- //
        // With the code when given, else with the secret when the host knows this device.
        // nullopt: a code is needed, or the challenge is malformed. The cost asked by the host is never followed
        _nodiscard std::optional<x::app::Value> answer(const x::app::Value& challenge, std::string_view code, std::string_view secretHex, const bool remember);
        _nodiscard bool verify(const x::app::Value& welcome) const; // false: refuse the host (possible man in the middle)

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const x::security::Bytes& nonce(void) const {return this->_nonce;};

        // ---------- Constructor --------- //
        ClientAuth(std::string app, x::security::Bytes fingerprint, const x::security::Argon2Cost& cost = {});
};

} // namespace end

#endif /* X_SECURITY_CLIENTAUTH_H */
