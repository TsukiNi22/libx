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
##  @file Store.hpp

File Description:
##  Who is accepted by this device now, and what it may do
\**************************************************************/

#ifndef X_XID_STORE_H
    #define X_XID_STORE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "Identity.hpp"                     // x::xid::Identity
    #include "lists.hpp"                        // x::xid::List, SignedList, Scopes, Versions
    #include <string_view>                      // std::string_view
    #include <filesystem>                       // std::filesystem::path
    #include <optional>                         // std::optional
    #include <cstdint>                          // std::uint64_t
    #include <chrono>                           // std::chrono::seconds, std::chrono::days
    #include <memory>                           // std::shared_ptr
    #include <string>                           // std::string
    #include <vector>                           // std::vector
    #include <mutex>                            // std::mutex

namespace x::xid::detail { // namespace start
struct Loaded; // what was read of the folder, private to the library
} // namespace end

namespace x::xid { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class StoreState {
    Ok,
    Rollback, // the list of this device is older than one it signed: nobody is accepted until paired again
    Broken,   // its own list can't be read: nobody is accepted
};

//----------------------------------------------------------------//
/* STRUCT */
// A device accepted now
struct Device {
    std::string id;
    std::string certificate; // PEM
    std::string name;
    x::xid::Scopes scopes;
    std::string introducer; // "": named by the list of this device, else the issuer whose list names it
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * The list of this device, the lists received and the highest version seen of each issuer, in the folder of the
 * identity. Every method reads what is on disk: what another process wrote counts at once
 *
 * Rights of a device:
 *  - named by the list of this device: what this list says, nothing from another list ("this computer wins"). A device
 *    named only by trusted lists is copied into it with what they give when this computer changes its rights
 *  - else: what the lists of the devices trusted (xid:trust) say, never xid:trust nor xid:intro (one hop only),
 *    and only xid:host from the list of an xid:intro one
 *  - minus everything revoked by this device. A revocation of a trusted list is copied into it before that list is
 *    saved, so it stays when the list is gone
 *  - a list received is believed until its end date, and X_XID_LEASE_DAYS after it arrived at most
 *
 * Thread safe, and safe between processes
*/
class Store {
    private:
        x::xid::Identity& _identity;
        std::chrono::seconds _lease;
        std::uint64_t _seen = 0; // what changed() saw last
        mutable std::mutex _lock;
        mutable std::shared_ptr<const x::xid::detail::Loaded> _loaded; // until something is written

    public:
        // ---------- Pre-Function -------- //
        /* read */
        _nodiscard x::xid::StoreState state(void) const;
        _nodiscard std::optional<x::xid::List> own(void) const; // nullopt: see state()
        _nodiscard std::vector<x::xid::Device> devices(void) const; // every device accepted now
        _nodiscard std::optional<x::xid::Device> device(std::string_view id) const; // nullopt: not accepted
        _nodiscard bool allows(std::string_view id, std::string_view scope) const; // no when in doubt
        _nodiscard bool revoked(std::string_view id) const;

        /* write: throw Read, Write, Encryption */
        // The device is named by this list with exactly these rights. Its id, "": not a device or a revoked key
        _nodiscard std::string grant(std::string_view certificate, std::string_view name, const x::xid::Scopes& scopes);
        // Same, adding these rights to the ones it has
        _nodiscard std::string add(std::string_view certificate, std::string_view name, const x::xid::Scopes& scopes);
        void revoke(std::string_view id); // the key is refused for ever, here and wherever this list is believed
        // Revoked in one application: every "<app>:*" right removed here, no linked list gives it back. The device is
        // named by this list with the rights left, even none. false: unknown or no such right
        _nodiscard bool drop(std::string_view id, std::string_view app);
        // drop() took this application away and no grant() nor add() gave a right of it since: not to be offered again
        _nodiscard bool dropped(std::string_view id, std::string_view app) const; // yes when in doubt
        _nodiscard bool replace(std::string_view old, std::string_view id); // both named: `id` gets the rights of `old`, which is revoked
        void renew(void); // new end date of the list of this device once half of the lease is gone

        /* exchange of lists */
        _nodiscard x::xid::Versions versions(void) const; // of every list held
        _nodiscard std::vector<x::xid::SignedList> newer(const x::xid::Versions& versions) const; // what the other side lacks
        _nodiscard std::optional<x::xid::SignedList> document(std::string_view issuer) const;
        // Kept when its issuer is a device known here and it is newer than what was seen: believed for its
        // signature, never for who carries it. The list of this device is never taken from another one
        _nodiscard bool accept(const x::xid::SignedList& document);

        /*
         * Browsers (web.hpp): known by the SHA-256 of their cookie, on this computer only, never in a list and never
         * with a right of "xid". An entry ends X_XID_WEB_DAYS after the last grantWeb() or extendWeb()
        */
        // A browser the application let in itself (its code, an old pairing): the rights add to those it has
        void grantWeb(std::string_view cookie, std::string_view name, const x::xid::Scopes& scopes);
        // Adds rights to a browser already known. false: unknown, revoked or ended, or one of these rights is of an
        // application which dropped it
        _nodiscard bool extendWeb(std::string_view cookie, const x::xid::Scopes& scopes);
        _nodiscard std::optional<x::xid::Device> web(std::string_view cookie) const; // the browser of this cookie
        _nodiscard bool allowsWeb(std::string_view cookie, std::string_view scope) const;
        _nodiscard std::vector<x::xid::Device> webDevices(void) const; // id: the hash, no certificate
        void setWebScopes(std::string_view id, const x::xid::Scopes& scopes); // replaces them; none: revoked. A right given clears its drop
        // As drop(), remembered with the browser until grantWeb() or setWebScopes() gives a right of the application.
        // A browser with no right left is neither shown nor known by web() until then
        _nodiscard bool dropWeb(std::string_view id, std::string_view app);
        _nodiscard bool droppedWeb(std::string_view id, std::string_view app) const; // yes when in doubt
        void revokeWeb(std::string_view id); // every application

        /* news */
        // true since the last call: something was written, here or by another process, or a lease ended. A session
        // which stays open asks it, then allows() again, at least once a minute
        _nodiscard bool changed(void);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline x::xid::Identity& identity(void) const          {return this->_identity;};
        _nodiscard inline const std::filesystem::path& folder(void) const {return this->_identity.home();};

        // ---------- Constructor --------- //
        // The list of this device is made on the first use
        _cold explicit Store(x::xid::Identity& identity, const std::chrono::seconds lease = std::chrono::days{X_XID_LEASE_DAYS});
        Store(const x::xid::Store&) = delete;
        x::xid::Store& operator=(const x::xid::Store&) = delete;
};

} // namespace end

#endif /* X_XID_STORE_H */
