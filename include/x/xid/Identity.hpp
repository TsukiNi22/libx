/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file Identity.hpp

File Description:
##  The one key of a device: its certificate, its id and the certificates of its applications
\**************************************************************/

#ifndef X_XID_IDENTITY_H
    #define X_XID_IDENTITY_H
    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_XID_DEVICE_DAYS (20 * 365) // life of the certificate of a device
    #define X_XID_APP_DAYS 30            // life of the certificate of an application, renewed when a third is left
    #define X_XID_APP_URI "xid:app:"     // then the name of the application: the alternative name of its certificate
    #define X_XID_APP_NAME_MAX 32

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                      // _cold, _nodiscard
    #include <x/security/crypto/SecretStore.hpp>    // x::security::SecretStore, SecretBackend
    #include <x/security/tls/Certificate.hpp>       // x::security::Identity
    #include <x/security/crypto/bytes.hpp>          // x::security::Bytes
    #include <string_view>                          // std::string_view
    #include <filesystem>                           // std::filesystem::path
    #include <optional>                             // std::optional
    #include <string>                               // std::string
    #include <vector>                               // std::vector
    #include <mutex>                                // std::mutex
    #include <map>                                  // std::map

namespace x::xid { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * One ECDSA P-256 key per device, shared by every application of the user. It signs its own certificate (a CA of
 * path length 0), the lists of the device and the short certificates its applications show in TLS
 * The id of a device is the SHA-256 of its public key, in hexadecimal
 * The key is kept by a SecretStore: a file readable by the user only when there is no keyring (backend() tells it)
 * Thread safe, and safe between processes sharing the folder
*/
class Identity {
    private:
        std::filesystem::path _home;
        x::security::SecretStore _secrets;
        std::string _key; // PEM (never logged!!!)
        std::string _certificate; // PEM
        std::string _id;
        std::map<std::string, x::security::Identity, std::less<>> _apps; // made or read, by name
        std::mutex _lock;

        // ---------- Pre-Function -------- //
        void load_(void); // read, or made on the first use, under the lock of the folder

    public:
        // ---------- Pre-Function -------- //
        // Certificate of the application then the one of the device, and the key of the former: what TLS serves.
        // Made or renewed when needed. throws InvalidArgument (name), Read, Write, Encryption
        _nodiscard x::security::Identity app(std::string_view name);
        _nodiscard x::security::Bytes sign(std::string_view domain, std::string_view data) const; // of "domain" '\0' data
        _nodiscard x::security::SecretBackend backend(void) const; // where the key is

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::string& id(void) const             {return this->_id;};
        _nodiscard inline const std::string& certificate(void) const    {return this->_certificate;};
        _nodiscard inline const std::filesystem::path& home(void) const {return this->_home;};

        // ---------- Constructor --------- //
        // nullopt: the keyring when there is one. throws Read, Write, Encryption
        _cold explicit Identity(std::filesystem::path home, const std::optional<bool> keyring = std::nullopt);
        Identity(const x::xid::Identity&) = delete;
        x::xid::Identity& operator=(const x::xid::Identity&) = delete;

        // ----------- Destructor --------- //
        ~Identity(); // the key is wiped
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold _nodiscard std::filesystem::path default_home(void); // data folder of "xid", the same for every application
_nodiscard bool valid_app_name(std::string_view name); // [a-z0-9-]+, X_XID_APP_NAME_MAX at most

/* certificate of a device */
_nodiscard std::string device_id(std::string_view certificate); // PEM, "": not the certificate of a device
_nodiscard bool verify_signature(std::string_view certificate, std::string_view domain, std::string_view data, std::string_view signature);

/*
 * The id of the device behind a TLS peer, from the chain it showed (PEM, its leaf first). nullopt unless the leaf is
 * a certificate of this application, in its dates, signed by the key of the device certificate which follows it
 * It only tells who it is: what it may do is asked to the Store
*/
_nodiscard std::optional<std::string> app_device(const std::vector<std::string>& chain, std::string_view app);

} // namespace end

#endif /* X_XID_IDENTITY_H */
