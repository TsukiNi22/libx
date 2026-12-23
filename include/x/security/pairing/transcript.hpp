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
##  @file transcript.hpp

File Description:
##  Bytes signed by the two sides of a pairing authentication
\**************************************************************/

#ifndef X_SECURITY_TRANSCRIPT_H
    #define X_SECURITY_TRANSCRIPT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _cold, _nodiscard
    #include "../crypto/bytes.hpp"  // x::security::Bytes
    #include <string_view>          // std::string_view

    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_NONCE_SIZE 32 // bytes of the nonce of each side

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Side {
    Client,
    Server,
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// "<app>-auth-v1|client" or "|server", then the raw nonces and the fingerprint of the certificate
// (tls-server-end-point binding: a man in the middle has another certificate). Same layout in the web clients
_cold _nodiscard x::security::Bytes auth_transcript(std::string_view app, std::string_view serverNonce, std::string_view clientNonce, std::string_view fingerprint, const x::security::Side side);

} // namespace end

#endif /* X_SECURITY_TRANSCRIPT_H */
