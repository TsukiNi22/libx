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
##  @file policy.hpp

File Description:
##  What the net section changes of a TLS context, OpenSSL staying in this one
\**************************************************************/

#ifndef X_SECURITY_TLS_POLICY_H
    #define X_SECURITY_TLS_POLICY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include "x/security/tls/Certificate.hpp"  // Identity
    #include "x/security/tls/Context.hpp"      // Context

namespace x::security::detail { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// Client context: neither the authorities nor the name are looked at, the caller comparing the fingerprint
void ignore_authorities(const x::security::Context& context);
// Server context: every client has to show a certificate, any of them is accepted, the caller comparing it
void require_peer_certificate(const x::security::Context& context);
// Client context: the certificate shown to a server asking for one. Throws Encryption
void present_identity(const x::security::Context& context, const x::security::Identity& identity);

} // namespace end

#endif /* X_SECURITY_TLS_POLICY_H */
