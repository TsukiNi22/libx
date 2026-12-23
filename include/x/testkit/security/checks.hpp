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
##  @file checks.hpp

File Description:
##  Security checks of a test: private files, secrets in texts, TLS refusals
\**************************************************************/

#ifndef X_TESTKIT_SECURITY_CHECKS_H
    #define X_TESTKIT_SECURITY_CHECKS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include <x/security/tls/Certificate.hpp>   // x::security::Identity
    #include <x/security/tls/Session.hpp>       // x::security::Session, Context
    #include <x/security/crypto/hash.hpp>       // x::security::Argon2Cost
    #include <string_view>                      // std::string_view
    #include <filesystem>                       // std::filesystem::path
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
/* files: what group or others can reach under `folder` (itself included), empty: all private. Always empty on Windows */
_nodiscard std::vector<std::filesystem::path> exposed_files(const std::filesystem::path& folder);

/* logs: the secrets found in the text, raw, in hexadecimal or in base64 (their index) */
_nodiscard std::vector<std::size_t> leaked_secrets(std::string_view text, const std::vector<std::string>& secrets);

/* TLS in memory */
_nodiscard bool handshake(x::security::Session& client, x::security::Session& server); // true: both established
_nodiscard bool accepts_old_tls(const x::security::Context& server); // a TLS 1.2 client got in (only!)

/* shortcuts */
_nodiscard const x::security::Identity& test_identity(void); // generated once per run

//----------------------------------------------------------------//
/* FUNCTION */
_nodiscard inline x::security::Argon2Cost fast_cost(void) {return {.memory = 64, .iterations = 1, .lanes = 1};}; // tests only: both sides must use it

} // namespace end

#endif /* X_TESTKIT_SECURITY_CHECKS_H */
