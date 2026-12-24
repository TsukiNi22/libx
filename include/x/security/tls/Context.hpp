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
##  @file Context.hpp

File Description:
##  Post-quantum TLS 1.3 settings of a server or of a client
\**************************************************************/

#ifndef X_SECURITY_CONTEXT_H
    #define X_SECURITY_CONTEXT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _nodiscard
    #include "Certificate.hpp"  // x::security::Identity
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string

    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_TLS_GROUPS "X25519MLKEM768:SecP256r1MLKEM768:X25519:secp256r1" // hybrid post-quantum key exchange first
    #define X_TLS_GROUPS_STRICT "X25519MLKEM768:SecP256r1MLKEM768" // native peers: post-quantum only
    #define X_TLS_GROUPS_CLASSIC "X25519:secp256r1" // OpenSSL < 3.5 (no ML-KEM)

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class TlsRole {
    Server,
    Client,
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * TLS 1.3 only, ML-KEM hybrid groups when OpenSSL has them, no session tickets, no compression.
 * A client context checks no authority: the peer is pinned (Session::peerFingerprint) (only!)
*/
class Context {
    private:
        struct State;
        std::unique_ptr<State> _state;

        // ---------- Constructor --------- //
        Context(const x::security::TlsRole role, const bool strictPq);

    public:
        // ---------- Pre-Function -------- //
        // Identity served to the clients asking this name (SNI), ignoring case. "" removes it. Thread safe
        void setNamed(std::string_view name, const x::security::Identity& identity);
        _nodiscard x::security::TlsRole role(void) const;
        _nodiscard void* handle(void) const; // SSL_CTX*

        /* factory */
        _cold _nodiscard static x::security::Context server(const x::security::Identity& identity, const bool strictPq = false); // throws Encryption
        _cold _nodiscard static x::security::Context client(const bool strictPq = false); // throws Encryption
        /*
         * For any web server (x::net::fetch): TLS 1.2 or newer, the certificate checked against the authorities of
         * the system (Windows: its certificate store), or against those of the PEM file `authority`
        */
        _cold _nodiscard static x::security::Context web(const std::filesystem::path& authority = {}); // throws Encryption, Read

        // ------------ Operator ---------- //
        Context& operator=(Context&& other) noexcept;

        // ---------- Constructor --------- //
        Context(Context&& other) noexcept;

        // ----------- Destructor --------- //
        ~Context();
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold _nodiscard bool pq_available(void); // the OpenSSL loaded has ML-KEM (>= 3.5)
_cold _nodiscard std::string tls_summary(void); // "TLS 1.3 / X25519MLKEM768 hybrid (OpenSSL x.y.z)"

} // namespace end

#endif /* X_SECURITY_CONTEXT_H */
