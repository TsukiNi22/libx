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
##  @file upgrade.hpp

File Description:
##  A pairing made before xid becomes a device of xid, once, on the proof of its secret
\**************************************************************/

#ifndef X_XID_UPGRADE_H
    #define X_XID_UPGRADE_H
    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_XID_UPGRADE_DOMAIN "xid-upgrade-v1"
    #define X_XID_UPGRADE_TYPE "xid-upgrade" // value of "t" in every message below: an application routes them by it

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "Store.hpp"                        // x::xid::Store
    #include "lists.hpp"                        // x::xid::Scopes
    #include <x/security/crypto/bytes.hpp>      // x::security::Bytes
    #include <x/app/settings/access.hpp>        // x::app::Value
    #include <string_view>                      // std::string_view
    #include <filesystem>                       // std::filesystem::path
    #include <optional>                         // std::optional
    #include <cstdint>                          // std::int64_t
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace x::xid { // namespace start

/*
 * Rules, all of them:
 *  - only over a connection of the application on which THIS old secret was just proven; never from an id a client
 *    states, a key shared by every device, a previous code, a banned or removed record
 *  - both sides prove the secret over the certificate of the computer, both nonces, both device certificates and the
 *    application, and both sign with their device key
 *  - the user of the computer is asked once before anything is stored
 *  - the rights are the ones it had, of this application only, never one of "xid"; a revoked key is refused
 *  - both sides then delete the old secret: one exchange per secret
 * The messages go on the connection of the application: it only carries them
 *
 *   device  start()          -> computer  {"t":"xid-upgrade", ...}
 *   computer answer(first)   -> device    proof of the computer
 *   device  finish(answer)   -> computer  proof of the device
 *   computer check(proof), the user says yes, accept() -> device
 *   device  done(result)
*/

//----------------------------------------------------------------//
/* STRUCT */
struct UpgradeBinding {
    std::string app;
    x::security::Bytes fingerprint; // of the certificate the computer serves, the one the device has pinned
    x::security::Bytes secret; // of the old pairing
};

struct UpgradeRequest {
    std::string device; // id
    std::string name;
    x::xid::Scopes scopes; // what it gets
};

// A pairing of an application not moved to xid yet, for the user to see and close
struct OldPairing {
    std::string app;
    std::string record; // its id in the registry of the application
    std::string name;
    std::int64_t lastSeen = 0; // seconds since 1970
};

//----------------------------------------------------------------//
/* CLASS */

// One object per connection, never used again after a failure
class UpgradeDevice {
    private:
        x::xid::Store& _store;
        x::xid::UpgradeBinding _binding;
        x::security::Bytes _nonce;
        std::string _host; // id of the computer, once proven
        std::string _certificate; // PEM, of the computer
        int _step = 0;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard x::app::Value start(void);
        _nodiscard std::optional<x::app::Value> finish(const x::app::Value& answer); // nullopt: not the computer paired before
        // true: stored, the computer is a device of xid now: delete the old secret
        _nodiscard bool done(const x::app::Value& result);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::string& host(void) const {return this->_host;};

        // ---------- Constructor --------- //
        UpgradeDevice(x::xid::Store& store, x::xid::UpgradeBinding binding);

        // ----------- Destructor --------- //
        ~UpgradeDevice(); // the secret is wiped
};

class UpgradeHost {
    private:
        x::xid::Store& _store;
        x::xid::UpgradeBinding _binding;
        x::xid::Scopes _had;
        x::security::Bytes _nonce;
        x::security::Bytes _theirs; // nonce of the device
        x::xid::UpgradeRequest _request;
        std::string _certificate; // PEM, of the device
        int _step = 0;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::optional<x::app::Value> answer(const x::app::Value& first); // nullopt: refused
        _nodiscard std::optional<x::xid::UpgradeRequest> check(const x::app::Value& proof); // nullopt: refused, else ask the user
        // Stored: delete the old record. The message for the device. throws Read, Write, Encryption
        _nodiscard x::app::Value accept(void);
        _nodiscard x::app::Value refuse(void) const;

        // ---------- Constructor --------- //
        // `had`: the rights of the old pairing as "<app>:<right>", those of another application are dropped
        UpgradeHost(x::xid::Store& store, x::xid::UpgradeBinding binding, x::xid::Scopes had);

        // ----------- Destructor --------- //
        ~UpgradeHost(); // the secret is wiped
};

/*
 * <home>/old.json. An application writes what it still has, xid shows it; when the user closes one, or revokes
 * or loses a device, the application removes the record and publishes again. Thread safe, safe between processes
*/
class OldPairings {
    private:
        std::filesystem::path _home;

    public:
        // ---------- Pre-Function -------- //
        void publish(std::string_view app, const std::vector<x::xid::OldPairing>& pairings); // the whole list of the application
        _nodiscard std::vector<x::xid::OldPairing> list(void) const;
        void close(std::string_view app, std::string_view record); // asked by the user
        _nodiscard std::vector<std::string> closed(std::string_view app) const; // records the application has to remove

        // ---------- Constructor --------- //
        explicit OldPairings(std::filesystem::path home): _home{std::move(home)} { /* Nothing */ };
};

} // namespace end

#endif /* X_XID_UPGRADE_H */
