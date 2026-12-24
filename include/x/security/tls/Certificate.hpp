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
##  @file Certificate.hpp

File Description:
##  Self-signed TLS identity of a host (ECDSA P-256), pinned by its clients
\**************************************************************/

#ifndef X_SECURITY_CERTIFICATE_H
    #define X_SECURITY_CERTIFICATE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _cold, _nodiscard
    #include "../crypto/bytes.hpp"  // x::security::Bytes
    #include <string_view>          // std::string_view
    #include <filesystem>           // std::filesystem::path
    #include <chrono>               // std::chrono::seconds, std::chrono::days
    #include <string>               // std::string
    #include <vector>               // std::vector

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Identity {
    std::string certificate; // PEM, the leaf first
    std::string key; // PEM private key (never logged!!!)
};

struct CertificateOptions {
    std::string app; // CN "<app> <host name>", O "<app>"
    std::vector<std::string> names; // DNS names beside localhost and the host name
    std::vector<std::string> addresses; // IP addresses beside the loopback ones (the LAN, the tailnet)
    std::chrono::days lifetime{5 * 365};
};

//----------------------------------------------------------------//
/* CLASS */

// <folder>/cert.pem and key.pem (0600), generated once
class Certificate {
    private:
        std::filesystem::path _folder;
        x::security::Identity _identity;
        x::security::Bytes _fingerprint; // sha256 of the DER certificate (tls-server-end-point binding)

    public:
        // ---------- Pre-Function -------- //
        // Read, or generated when missing, unreadable, expiring within 7 days or asked
        void load(const x::security::CertificateOptions& options, const bool regenerate = false);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const x::security::Identity& identity(void) const {return this->_identity;};
        _nodiscard inline const x::security::Bytes& fingerprint(void) const {return this->_fingerprint;};
        _nodiscard inline const std::filesystem::path& folder(void) const   {return this->_folder;};

        // ---------- Constructor --------- //
        explicit Certificate(std::filesystem::path folder): _folder{std::move(folder)} { /* Nothing */ }; // load() reads it
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* identity */
_cold _nodiscard x::security::Identity generate_identity(const x::security::CertificateOptions& options); // throws Encryption

/* certificate in PEM */
_nodiscard x::security::Bytes certificate_fingerprint(std::string_view pem); // sha256 of the DER, empty: not a certificate
_nodiscard bool certificate_valid_for(std::string_view pem, const std::chrono::seconds duration); // still valid after this duration
_nodiscard bool certificate_covers(std::string_view pem, std::string_view name); // the name is one of its DNS names

/* fingerprint */
_nodiscard std::string fingerprint_text(std::string_view fingerprint); // "AB:CD:..."
_nodiscard std::string fingerprint_short(std::string_view fingerprint); // first 8 bytes "ABCD EF01 ...", shown next to the code
// Words of a fixed list of 2048, joined by '-', 11 bits each, to be read aloud and compared. count <= 23
_nodiscard std::string fingerprint_words(std::string_view fingerprint, const std::size_t count = 6);

} // namespace end

#endif /* X_SECURITY_CERTIFICATE_H */
