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
##  @file lists.cpp

File Description:
##  Signed lists of the devices and the rights
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/bytes.hpp"
#include "x/xid/lists.hpp"
#include "common.hpp"
#include <algorithm>
#include <cstdint>
#include <array>

//----------------------------------------------------------------//
/* DEFINE */
#define X_XID_INTEGER_MAX ((std::uint64_t{1} << 53) - 1) // exact in every JSON reader
#define X_XID_SCOPE_PART_MAX 32
#define X_XID_ENTRY_SCOPES_MAX 256

//----------------------------------------------------------------//
/* name */

// Bytes of the code point at `at`, 0: not UTF-8
_nodiscard static std::size_t code_point(std::string_view text, const std::size_t at, std::uint32_t& point)
{
    const unsigned char first = static_cast<unsigned char>(text[at]);
    const std::size_t size = first < 0x80 ? 1 : (first & 0xE0) == 0xC0 ? 2 : (first & 0xF0) == 0xE0 ? 3 : (first & 0xF8) == 0xF0 ? 4 : 0;
    constexpr std::array<std::uint32_t, 5> lowest = {0, 0, 0x80, 0x800, 0x10000};

    if (size == 0 || at + size > text.size()) return 0;
    point = size == 1 ? first : first & (0x7FU >> size);
    for (std::size_t i = 1; i < size; ++i) {
        const unsigned char next = static_cast<unsigned char>(text[at + i]);

        if ((next & 0xC0) != 0x80) return 0;
        point = (point << 6) | (next & 0x3FU);
    }
    if (point < lowest[size] || point > 0x10FFFF || (point >= 0xD800 && point <= 0xDFFF)) return 0;
    return size;
}

// Not a control, a line break, or a mark which hides or reorders the text around it
_nodiscard static bool printable(const std::uint32_t point)
{
    return point >= 0x20 && !(point >= 0x7F && point <= 0x9F) && !(point >= 0x200B && point <= 0x200F)
        && !(point >= 0x2028 && point <= 0x202E) && !(point >= 0x2060 && point <= 0x2069) && point != 0xFEFF;
}

_nodiscard std::string x::xid::clean_name(std::string_view name)
{
    std::string clean;

    for (std::size_t at = 0; at < name.size();) {
        std::uint32_t point = 0;
        const std::size_t size = code_point(name, at, point);

        if (size == 0) {
            ++at;
            continue;
        }
        if (printable(point)) {
            if (clean.size() + size > X_XID_NAME_MAX) break;
            clean += name.substr(at, size);
        }
        at += size;
    }
    return clean;
}

//----------------------------------------------------------------//
/* scope */
_nodiscard static bool scope_part(std::string_view part)
{
    return !part.empty() && part.size() <= X_XID_SCOPE_PART_MAX && std::all_of(part.begin(), part.end(), [](const char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
    });
}

_nodiscard bool x::xid::valid_scope(std::string_view scope)
{
    const std::size_t colon = scope.find(':');

    return colon != std::string_view::npos && scope_part(scope.substr(0, colon)) && scope_part(scope.substr(colon + 1));
}

_nodiscard std::string x::xid::scope_of(std::string_view app, std::string_view right)
{
    std::string scope(app);

    scope += ':';
    scope += right;
    return scope;
}

//----------------------------------------------------------------//
/* signed list */
_nodiscard x::xid::SignedList x::xid::sign_list(const x::xid::List& list, const x::xid::Identity& identity)
{
    x::app::Value devices = x::app::Value::object();
    x::app::Value revoked = x::app::Value::object();

    for (const auto& [id, entry]: list.devices) {
        devices[id] = {{"cert", entry.certificate}, {"name", entry.name}, {"scopes", entry.scopes}};
    }
    for (const auto& [id, when]: list.revoked) revoked[id] = when;

    const x::app::Value value = {
        {"v", 1}, {"issuer", list.issuer}, {"version", list.version}, {"issued", list.issued}, {"expires", list.expires},
        {"devices", devices}, {"revoked", revoked},
    };
    const x::security::Bytes payload = value.dump(-1, ' ', false, x::app::Value::error_handler_t::replace);

    return {payload, identity.sign(X_XID_LIST_DOMAIN, payload)};
}

_nodiscard static bool integer(const x::app::Value& value)
{
    return value.is_number_unsigned() && value.get<std::uint64_t>() <= X_XID_INTEGER_MAX;
}

_nodiscard static std::optional<x::xid::Entry> read_entry(const std::string& id, const x::app::Value& value)
{
    if (!value.is_object() || value.size() != 3 || !value.contains("cert") || !value.contains("name") || !value.contains("scopes")) return std::nullopt;

    const x::app::Value& certificate = value["cert"];
    const x::app::Value& name = value["name"];
    const x::app::Value& scopes = value["scopes"];

    if (!certificate.is_string() || !name.is_string() || !scopes.is_array() || scopes.size() > X_XID_ENTRY_SCOPES_MAX) return std::nullopt;

    x::xid::Entry entry{certificate.get<std::string>(), name.get<std::string>(), {}};

    // The id is the key of the certificate, or a device would pass for another one
    if (id.empty() || x::xid::device_id(entry.certificate) != id || x::xid::clean_name(entry.name) != entry.name) return std::nullopt;
    for (const x::app::Value& scope: scopes) {
        if (!scope.is_string() || !x::xid::valid_scope(scope.get<std::string>())) return std::nullopt;
        entry.scopes.insert(scope.get<std::string>());
    }
    return entry;
}

_nodiscard static bool is_id(std::string_view text)
{
    return text.size() == 64 && std::all_of(text.begin(), text.end(), [](const char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}

_nodiscard std::optional<x::xid::List> x::xid::open_list(const x::xid::SignedList& document, std::string_view certificate)
{
    // The signature before anything of the content is read
    if (document.payload.size() > X_XID_LIST_MAX
        || !x::xid::verify_signature(certificate, X_XID_LIST_DOMAIN, document.payload, document.signature)) return std::nullopt;

    const std::optional<x::app::Value> value = x::xid::detail::parse_object(document.payload, X_XID_LIST_MAX);

    if (!value || value->size() != 7) return std::nullopt;
    for (const char* key: {"v", "issuer", "version", "issued", "expires", "devices", "revoked"}) {
        if (!value->contains(key)) return std::nullopt;
    }
    if (!integer((*value)["v"]) || (*value)["v"].get<std::uint64_t>() != 1 || !(*value)["issuer"].is_string()
        || !integer((*value)["version"]) || !integer((*value)["issued"]) || !integer((*value)["expires"])
        || !(*value)["devices"].is_object() || !(*value)["revoked"].is_object()) return std::nullopt;

    x::xid::List list;

    list.issuer = (*value)["issuer"].get<std::string>();
    list.version = (*value)["version"].get<std::uint64_t>();
    list.issued = (*value)["issued"].get<std::int64_t>();
    list.expires = (*value)["expires"].get<std::int64_t>();
    if (list.issuer.empty() || list.issuer != x::xid::device_id(certificate)) return std::nullopt;
    for (const auto& [id, device]: (*value)["devices"].items()) {
        std::optional<x::xid::Entry> entry = read_entry(id, device);

        if (!entry) return std::nullopt;
        list.devices.emplace(id, std::move(*entry));
    }
    for (const auto& [id, when]: (*value)["revoked"].items()) {
        if (!is_id(id) || !integer(when)) return std::nullopt;
        list.revoked.emplace(id, when.get<std::int64_t>());
    }
    return list;
}

_nodiscard x::app::Value x::xid::list_value(const x::xid::SignedList& document)
{
    return {{"payload", x::security::to_base64(document.payload)}, {"signature", x::security::to_base64(document.signature)}};
}

_nodiscard std::optional<x::xid::SignedList> x::xid::list_from(const x::app::Value& value)
{
    if (!value.is_object() || !value.contains("payload") || !value.contains("signature")
        || !value["payload"].is_string() || !value["signature"].is_string()) return std::nullopt;

    std::optional<x::security::Bytes> payload = x::security::from_base64(value["payload"].get<std::string>());
    std::optional<x::security::Bytes> signature = x::security::from_base64(value["signature"].get<std::string>());

    if (!payload || !signature) return std::nullopt;
    return x::xid::SignedList{std::move(*payload), std::move(*signature)};
}
