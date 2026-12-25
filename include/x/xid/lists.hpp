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
##  @file lists.hpp

File Description:
##  Rights and revocations of the devices a device knows, signed by its key
\**************************************************************/

#ifndef X_XID_LISTS_H
    #define X_XID_LISTS_H
    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_XID_SCOPE_HOST "xid:host"   // a computer this device may connect to
    #define X_XID_SCOPE_TRUST "xid:trust" // its list is believed for the devices this one does not name
    #define X_XID_SCOPE_INTRO "xid:intro" // its list is believed for the computers it names, nothing else
    #define X_XID_LIST_DOMAIN "xid-list-v1"
    #define X_XID_LEASE_DAYS 7            // a list received is believed this long at most
    #define X_XID_NAME_MAX 64             // bytes of the name of a device, printable UTF-8
    #define X_XID_SCOPES_MAX 32           // rights a device may ask for at once
    #define X_XID_FRAME_MAX 262144        // bytes of one message of a pairing or of a connection

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include "Identity.hpp"                     // x::xid::Identity
    #include <x/security/crypto/bytes.hpp>      // x::security::Bytes
    #include <x/app/settings/access.hpp>        // x::app::Value
    #include <string_view>                      // std::string_view
    #include <optional>                         // std::optional
    #include <cstdint>                          // std::int64_t, std::uint64_t
    #include <string>                           // std::string
    #include <map>                              // std::map
    #include <set>                              // std::set

namespace x::xid { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Scopes = std::set<std::string, std::less<>>; // "<app>:<right>"
using Versions = std::map<std::string, std::uint64_t, std::less<>>; // <issuer, version of its list>

//----------------------------------------------------------------//
/* STRUCT */
struct Entry {
    std::string certificate; // PEM
    std::string name;
    x::xid::Scopes scopes;
};

struct List {
    std::string issuer; // id of the device which signs it
    std::uint64_t version = 0; // grows with every write, never goes back
    std::int64_t issued = 0; // seconds since 1970, clock of the issuer
    std::int64_t expires = 0;
    std::map<std::string, x::xid::Entry, std::less<>> devices; // by id
    std::map<std::string, std::int64_t, std::less<>> revoked; // <id, when>: final for the key
};

// As carried and stored: the signed bytes are kept as they are, never written again before the check
struct SignedList {
    x::security::Bytes payload; // JSON
    x::security::Bytes signature; // ECDSA P-256 SHA-256 of X_XID_LIST_DOMAIN '\0' payload
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* scope */
_nodiscard bool valid_scope(std::string_view scope); // [a-z0-9-]+:[a-z0-9-]+
_nodiscard std::string scope_of(std::string_view app, std::string_view right); // "<app>:<right>"
_nodiscard std::string clean_name(std::string_view name); // printable, cut at X_XID_NAME_MAX

/* signed list */
_nodiscard x::xid::SignedList sign_list(const x::xid::List& list, const x::xid::Identity& identity); // throws Encryption
// The signature of this certificate first, then every field: nullopt when anything is not as written here
_nodiscard std::optional<x::xid::List> open_list(const x::xid::SignedList& document, std::string_view certificate);
_nodiscard x::app::Value list_value(const x::xid::SignedList& document); // {"payload": base64, "signature": base64}
_nodiscard std::optional<x::xid::SignedList> list_from(const x::app::Value& value);

} // namespace end

#endif /* X_XID_LISTS_H */
