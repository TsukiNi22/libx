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
##  @file Store.cpp

File Description:
##  Lists held, rights, revocations, versions never going back
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/app/paths/files.hpp"
#include "x/xid/Store.hpp"
#include "x/xid/web.hpp"
#include "common.hpp"
#include <system_error>
#include <algorithm>
#include <utility>
#include <set>

//----------------------------------------------------------------//
/* DEFINE */
#define X_XID_STATE_MAX (64 * 1024)                         // of the floors, the arrival dates and the generation
#define X_XID_DOCUMENT_MAX (2 * X_XID_LIST_MAX + 1024)      // of a list as stored, base64
#define X_XID_WEB_MAX (256 * 1024)

using Floors = std::map<std::string, std::uint64_t, std::less<>>;

namespace x::xid::detail { // namespace start

struct Received {
    x::xid::List list;
    std::int64_t until = 0; // believed before this time, by the clock of this device
    bool trusted = false;   // xid:trust, else xid:intro
};

struct Loaded {
    std::string generation;
    x::xid::StoreState state = x::xid::StoreState::Broken;
    x::xid::List own; // empty when it can't be read
    std::vector<x::xid::detail::Received> received;
};

} // namespace end

using Loaded = x::xid::detail::Loaded;

//----------------------------------------------------------------//
/* files */
_nodiscard static std::int64_t now_seconds(void)
{
    return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}

_nodiscard static bool is_id(std::string_view text)
{
    return text.size() == 64 && std::all_of(text.begin(), text.end(), [](const char c) {
        return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    });
}

_nodiscard static std::filesystem::path list_file(const x::xid::Identity& identity, std::string_view issuer)
{
    return identity.home() / "store" / (std::string(issuer) + ".json");
}

_nodiscard static std::string read_generation(const x::xid::Identity& identity)
{
    return x::app::read_file(identity.home() / "store" / "generation", X_XID_STATE_MAX).value_or("");
}

// Written last: the others read everything again
static void bump(const x::xid::Identity& identity)
{
    x::app::write_file(identity.home() / "store" / "generation", x::security::random_id(), x::app::Access::Private);
}

_nodiscard static std::optional<x::xid::SignedList> read_document(const x::xid::Identity& identity, std::string_view issuer)
{
    const std::optional<std::string> text = x::app::read_file(list_file(identity, issuer), X_XID_DOCUMENT_MAX);

    if (!text) return std::nullopt;

    const std::optional<x::app::Value> value = x::xid::detail::parse_object(*text, X_XID_DOCUMENT_MAX);

    if (!value) return std::nullopt;
    return x::xid::list_from(*value);
}

static void write_document(const x::xid::Identity& identity, std::string_view issuer, const x::xid::SignedList& document)
{
    x::app::write_file(list_file(identity, issuer), x::xid::list_value(document).dump(), x::app::Access::Private);
}

// <id, number> kept in a small JSON object
_nodiscard static Floors numbers(const std::optional<std::string>& text)
{
    Floors found;

    if (!text) return found;

    const std::optional<x::app::Value> value = x::xid::detail::parse_object(*text, X_XID_STATE_MAX);

    if (!value) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "A file of xid is broken");
    for (const auto& [id, number]: value->items()) {
        if (!number.is_number_unsigned()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "A file of xid is broken");
        found.emplace(id, number.get<std::uint64_t>());
    }
    return found;
}

_nodiscard static std::string numbers_text(const Floors& values)
{
    x::app::Value object = x::app::Value::object();

    for (const auto& [id, number]: values) object[id] = number;
    return object.dump();
}

// The highest versions are kept beside the key: putting old files back does not bring them back
_nodiscard static x::security::SecretStore floor_store(const x::xid::Identity& identity)
{
    return {"xid", identity.home(), "provider", identity.backend() == x::security::SecretBackend::Keyring};
}

_nodiscard static Floors read_floors(const x::xid::Identity& identity)
{
    x::security::SecretStore secrets = floor_store(identity);

    return numbers(secrets.get(x::xid::detail::secret_name(identity.home(), "floors")));
}

static void write_floors(const x::xid::Identity& identity, const Floors& floors)
{
    x::security::SecretStore secrets = floor_store(identity);

    secrets.set(x::xid::detail::secret_name(identity.home(), "floors"), numbers_text(floors));
}

_nodiscard static std::uint64_t floor_of(const Floors& floors, std::string_view issuer)
{
    const auto found = floors.find(issuer);

    return found == floors.end() ? 0 : found->second;
}

_nodiscard static Floors read_arrivals(const x::xid::Identity& identity)
{
    return numbers(x::app::read_file(identity.home() / "store" / "seen.json", X_XID_STATE_MAX));
}

//----------------------------------------------------------------//
/* loading */
_nodiscard static bool has_scope(const x::xid::Entry& entry, const char* scope)
{
    return entry.scopes.contains(std::string_view(scope));
}

_nodiscard static std::shared_ptr<const Loaded> load(const x::xid::Identity& identity, const std::chrono::seconds lease)
{
    const std::shared_ptr<Loaded> loaded = std::make_shared<Loaded>();

    try {
        loaded->generation = read_generation(identity);

        // Floors before the lists: a list is written before its floor, so what is read after is never older
        const Floors floors = read_floors(identity);
        const std::optional<x::xid::SignedList> document = read_document(identity, identity.id());

        if (!document) return loaded;

        std::optional<x::xid::List> own = x::xid::open_list(*document, identity.certificate());

        if (!own) return loaded;

        const std::uint64_t floor = floor_of(floors, identity.id());

        // No floor at all for a list written many times: what would tell an old copy from the last one is lost
        if (floor == 0 && own->version > 1) return loaded;
        loaded->own = std::move(*own);
        loaded->state = loaded->own.version < floor ? x::xid::StoreState::Rollback : x::xid::StoreState::Ok;
        if (loaded->state != x::xid::StoreState::Ok) return loaded;

        const Floors arrivals = read_arrivals(identity);

        for (const auto& [issuer, entry]: loaded->own.devices) {
            const bool trusted = has_scope(entry, X_XID_SCOPE_TRUST);

            if ((!trusted && !has_scope(entry, X_XID_SCOPE_INTRO)) || loaded->own.revoked.contains(issuer)) continue;

            const std::optional<x::xid::SignedList> received = read_document(identity, issuer);

            if (!received) continue;

            std::optional<x::xid::List> list = x::xid::open_list(*received, entry.certificate);

            if (!list || list->version < floor_of(floors, issuer)) continue;

            // Never longer than our own lease, whatever its issuer wrote
            const std::int64_t until = std::min(list->expires, static_cast<std::int64_t>(floor_of(arrivals, issuer)) + static_cast<std::int64_t>(lease.count()));

            loaded->received.push_back({std::move(*list), until, trusted});
        }
    } catch (const utils::exception::IException&) {
        loaded->state = x::xid::StoreState::Broken;
        loaded->received.clear();
    }
    return loaded;
}

// Read again only when something was written; a failure is never kept
_nodiscard static std::shared_ptr<const Loaded> current(const x::xid::Identity& identity, const std::chrono::seconds lease,
    std::shared_ptr<const Loaded>& kept)
{
    if (kept && !kept->generation.empty()) {
        try {
            if (read_generation(identity) == kept->generation) return kept;
        } catch (const utils::exception::IException&) {
            kept.reset();
        }
    }

    const std::shared_ptr<const Loaded> loaded = load(identity, lease);

    kept = loaded->state == x::xid::StoreState::Ok ? loaded : nullptr;
    return loaded;
}

//----------------------------------------------------------------//
/* rights */
_nodiscard static std::optional<x::xid::Device> find_device(const Loaded& loaded, std::string_view self, std::string_view id, const std::int64_t now)
{
    if (loaded.state != x::xid::StoreState::Ok || id == self || loaded.own.revoked.contains(id)) return std::nullopt;

    const auto named = loaded.own.devices.find(id);

    for (const x::xid::detail::Received& received: loaded.received) {
        if (received.trusted && received.until > now && received.list.revoked.contains(id)) return std::nullopt;
    }
    // Named here: only what this list says ("this computer wins")
    if (named != loaded.own.devices.end()) {
        return x::xid::Device{named->first, named->second.certificate, named->second.name, named->second.scopes, ""};
    }

    std::optional<x::xid::Device> found;

    for (const x::xid::detail::Received& received: loaded.received) {
        const auto entry = received.list.devices.find(id);

        if (received.until <= now || entry == received.list.devices.end()) continue;

        x::xid::Scopes scopes;

        // One hop: nobody is trusted for its lists through another one
        for (const std::string& scope: entry->second.scopes) {
            if (scope == X_XID_SCOPE_TRUST || scope == X_XID_SCOPE_INTRO) continue;
            if (received.trusted || scope == X_XID_SCOPE_HOST) scopes.insert(scope);
        }
        if (scopes.empty()) continue;
        if (!found) found = x::xid::Device{entry->first, entry->second.certificate, entry->second.name, {}, received.list.issuer};
        found->scopes.merge(scopes);
    }
    return found;
}

//----------------------------------------------------------------//
/* writing: under the lock of the folder */

// The list of this device with a new version, its floor, then what tells the others
static void write_own(const x::xid::Identity& identity, const std::chrono::seconds lease, x::xid::List list)
{
    Floors floors = read_floors(identity);

    list.issuer = identity.id();
    list.version = std::max(list.version, floor_of(floors, identity.id())) + 1;
    list.issued = now_seconds();
    list.expires = list.issued + static_cast<std::int64_t>(lease.count());

    const x::xid::SignedList document = x::xid::sign_list(list, identity);

    if (document.payload.size() > X_XID_LIST_MAX) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "The list of this device is full");
    write_document(identity, identity.id(), document);
    floors[identity.id()] = list.version;
    write_floors(identity, floors);
    bump(identity);
}

// What a change starts from. An old or unreadable list is never taken back: no device, the revocations still known
_nodiscard static x::xid::List base_of(const Loaded& loaded)
{
    x::xid::List list = loaded.own;

    if (loaded.state != x::xid::StoreState::Ok) list.devices.clear();
    return list;
}

_nodiscard static std::string app_of(std::string_view scope)
{
    return std::string(scope.substr(0, scope.find(':')));
}

/* applications which dropped a device: {"<id>": ["<app>"]} */
_nodiscard static x::app::Value read_dropped(const x::xid::Identity& identity)
{
    const std::optional<std::string> text = x::app::read_file(identity.home() / "store" / "dropped.json", X_XID_WEB_MAX);
    std::optional<x::app::Value> value = text ? x::xid::detail::parse_object(*text, X_XID_WEB_MAX) : std::nullopt;

    return value ? *value : x::app::Value::object();
}

// The "dropped" array of a JSON object, or of a browser
_nodiscard static std::set<std::string, std::less<>> names_of(const x::app::Value& object, std::string_view name)
{
    std::set<std::string, std::less<>> names;

    if (!object.is_object()) return names;

    const x::app::Value::const_iterator found = object.find(name);

    if (found == object.end() || !found->is_array()) return names;
    for (const x::app::Value& app: *found) {
        if (app.is_string()) names.insert(app.get<std::string>());
    }
    return names;
}

static void write_dropped(const x::xid::Identity& identity, const x::app::Value& dropped)
{
    x::app::write_file(identity.home() / "store" / "dropped.json", dropped.dump(), x::app::Access::Private);
}

// A new yes of the user: what these rights name is no longer dropped
static void forget_drops(const x::xid::Identity& identity, const std::string& id, const x::xid::Scopes& given)
{
    x::app::Value dropped = read_dropped(identity);
    std::set<std::string, std::less<>> names = names_of(dropped, id);
    std::size_t forgotten = 0;

    for (const std::string& scope: given) forgotten += names.erase(app_of(scope));
    if (forgotten == 0) return;
    if (names.empty()) {
        dropped.erase(id);
    } else {
        dropped[id] = names;
    }
    write_dropped(identity, dropped);
}

// Its id, "": not a device, this device, a revoked key or too many rights
_nodiscard static std::string accept_device(const x::xid::Identity& identity, const std::chrono::seconds lease,
    std::string_view certificate, std::string_view name, const x::xid::Scopes& scopes, const bool adding)
{
    const std::string id = x::xid::device_id(certificate);

    if (id.empty() || id == identity.id()) return {};

    const x::xid::detail::FolderLock lock(identity.home());
    const std::shared_ptr<const Loaded> loaded = load(identity, lease);
    x::xid::List list = base_of(*loaded);

    if (list.revoked.contains(id)) return {};

    x::xid::Entry entry{std::string(certificate), x::xid::clean_name(name), {}};

    // What it may do now, named here or only by trusted lists
    if (adding) {
        std::optional<x::xid::Device> known = find_device(*loaded, identity.id(), id, now_seconds());

        if (known) entry.scopes = std::move(known->scopes);
    }
    for (const std::string& scope: scopes) {
        if (x::xid::valid_scope(scope)) entry.scopes.insert(scope);
    }
    if (entry.scopes.size() > X_XID_ENTRY_SCOPES_MAX) return {};
    list.devices.insert_or_assign(id, std::move(entry));
    write_own(identity, lease, std::move(list));
    forget_drops(identity, id, scopes);
    return id;
}

// Every "<app>:*" right out, false: there was none
_nodiscard static bool drop_app(x::xid::Scopes& scopes, std::string_view app)
{
    const std::string prefix = std::string(app) + ':';

    return std::erase_if(scopes, [&prefix](const std::string& scope) {return scope.starts_with(prefix);}) != 0;
}

//----------------------------------------------------------------//
/* web */
_nodiscard static x::app::Value read_web(const x::xid::Identity& identity)
{
    const std::optional<std::string> text = x::app::read_file(identity.home() / "store" / "web.json", X_XID_WEB_MAX);

    if (!text) return x::app::Value::object();

    std::optional<x::app::Value> value = x::xid::detail::parse_object(*text, X_XID_WEB_MAX);

    if (!value) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "The browsers paired with xid can't be read");
    return *value;
}

// Never a right of xid: a cookie is not a device
_nodiscard static bool web_scope(std::string_view scope)
{
    return x::xid::valid_scope(scope) && !scope.starts_with("xid:");
}

_nodiscard static x::xid::Scopes web_scopes(const x::app::Value& entry)
{
    x::xid::Scopes scopes;

    if (!entry.is_object() || !entry.contains("scopes") || !entry["scopes"].is_array()) return scopes;
    for (const x::app::Value& scope: entry["scopes"]) {
        if (scope.is_string() && web_scope(scope.get<std::string>())) scopes.insert(scope.get<std::string>());
    }
    return scopes;
}

// Not ended: an entry without a date is not believed
_nodiscard static bool web_live(const x::app::Value& entry)
{
    return entry.is_object() && entry.contains("until") && entry["until"].is_number_integer() && entry["until"].get<std::int64_t>() > now_seconds();
}

// nullptr: unknown or ended
_nodiscard static const x::app::Value* web_find(const x::app::Value& web, const std::string& id)
{
    const x::app::Value::const_iterator found = web.find(id);

    return found != web.end() && web_live(*found) ? &*found : nullptr;
}

_nodiscard static std::string web_name(const x::app::Value& entry)
{
    const bool named = entry.is_object() && entry.contains("name") && entry["name"].is_string();

    return named ? x::xid::clean_name(entry["name"].get<std::string>()) : "";
}

_nodiscard static std::string web_id(std::string_view cookie)
{
    return x::security::to_hex(x::security::sha256(cookie));
}

_nodiscard static x::app::Value web_entry(std::string_view name, x::xid::Scopes kept, const x::xid::Scopes& added,
    std::set<std::string, std::less<>> dropped)
{
    const std::chrono::seconds age = std::chrono::days{X_XID_WEB_DAYS};

    for (const std::string& scope: added) {
        if (!web_scope(scope)) continue;
        kept.insert(scope);
        dropped.erase(app_of(scope));
    }
    return {{"name", std::string(name)}, {"scopes", kept}, {"dropped", dropped}, {"until", now_seconds() + age.count()}};
}

// The ended ones are dropped
static void write_web(const x::xid::Identity& identity, const x::app::Value& web)
{
    x::app::Value live = x::app::Value::object();

    for (const auto& [id, entry]: web.items()) {
        if (web_live(entry)) live[id] = entry;
    }
    x::app::write_file(identity.home() / "store" / "web.json", live.dump(), x::app::Access::Private);
    bump(identity);
}

//----------------------------------------------------------------//
/* CLASS */

/* read */
_nodiscard x::xid::StoreState x::xid::Store::state(void) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    return current(this->_identity, this->_lease, this->_loaded)->state;
}

_nodiscard std::optional<x::xid::List> x::xid::Store::own(void) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const std::shared_ptr<const Loaded> loaded = current(this->_identity, this->_lease, this->_loaded);

    if (loaded->state != x::xid::StoreState::Ok) return std::nullopt;
    return loaded->own;
}

_nodiscard std::vector<x::xid::Device> x::xid::Store::devices(void) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const std::shared_ptr<const Loaded> loaded = current(this->_identity, this->_lease, this->_loaded);
    const std::int64_t now = now_seconds();
    std::set<std::string, std::less<>> ids;
    std::vector<x::xid::Device> found;

    for (const auto& [id, entry]: loaded->own.devices) ids.insert(id);
    for (const x::xid::detail::Received& received: loaded->received) {
        for (const auto& [id, entry]: received.list.devices) ids.insert(id);
    }
    for (const std::string& id: ids) {
        std::optional<x::xid::Device> device = find_device(*loaded, this->_identity.id(), id, now);

        if (device) found.push_back(std::move(*device));
    }
    return found;
}

_nodiscard std::optional<x::xid::Device> x::xid::Store::device(std::string_view id) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    return find_device(*current(this->_identity, this->_lease, this->_loaded), this->_identity.id(), id, now_seconds());
}

_nodiscard bool x::xid::Store::allows(std::string_view id, std::string_view scope) const
{
    try {
        const std::optional<x::xid::Device> found = this->device(id);

        return found && found->scopes.contains(scope);
    } catch (const utils::exception::IException&) {
        return false;
    }
}

_nodiscard bool x::xid::Store::revoked(std::string_view id) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    return current(this->_identity, this->_lease, this->_loaded)->own.revoked.contains(id);
}

/* write */
_nodiscard std::string x::xid::Store::grant(std::string_view certificate, std::string_view name, const x::xid::Scopes& scopes)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    return accept_device(this->_identity, this->_lease, certificate, name, scopes, false);
}

_nodiscard std::string x::xid::Store::add(std::string_view certificate, std::string_view name, const x::xid::Scopes& scopes)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    return accept_device(this->_identity, this->_lease, certificate, name, scopes, true);
}

void x::xid::Store::revoke(std::string_view id)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    if (!is_id(id) || id == this->_identity.id()) return;

    const x::xid::detail::FolderLock lock(this->_identity.home());
    x::xid::List list = base_of(*load(this->_identity, this->_lease));
    const auto named = list.devices.find(id);

    if (named != list.devices.end()) list.devices.erase(named);
    list.revoked.try_emplace(std::string(id), now_seconds());
    write_own(this->_identity, this->_lease, std::move(list));
}

_nodiscard bool x::xid::Store::replace(std::string_view old, std::string_view id)
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const x::xid::detail::FolderLock lock(this->_identity.home());
    const std::shared_ptr<const Loaded> loaded = load(this->_identity, this->_lease);
    x::xid::List list = base_of(*loaded);
    const auto before = list.devices.find(old);
    const auto after = list.devices.find(id);

    if (old == id || before == list.devices.end() || after == list.devices.end()) return false;
    after->second.scopes.insert(before->second.scopes.begin(), before->second.scopes.end());
    if (after->second.scopes.size() > X_XID_ENTRY_SCOPES_MAX) return false;
    list.revoked.try_emplace(before->first, now_seconds());
    list.devices.erase(before);
    write_own(this->_identity, this->_lease, std::move(list));
    return true;
}

_nodiscard bool x::xid::Store::dropped(std::string_view id, std::string_view app) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    try {
        return names_of(read_dropped(this->_identity), id).contains(app);
    } catch (const utils::exception::IException&) {
        return true;
    }
}

_nodiscard bool x::xid::Store::drop(std::string_view id, std::string_view app)
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const x::xid::detail::FolderLock lock(this->_identity.home());
    const std::shared_ptr<const Loaded> loaded = load(this->_identity, this->_lease);
    std::optional<x::xid::Device> found = find_device(*loaded, this->_identity.id(), id, now_seconds());

    if (!found || !drop_app(found->scopes, app)) return false;
    // Rights of several lists together may be more than one entry holds: the last ones are lost, never added
    while (found->scopes.size() > X_XID_ENTRY_SCOPES_MAX) found->scopes.erase(std::prev(found->scopes.end()));

    x::xid::List list = base_of(*loaded);
    x::app::Value dropped = read_dropped(this->_identity);
    std::set<std::string, std::less<>> names = names_of(dropped, found->id);

    // Remembered before the list says it: who sees the change finds why
    names.insert(std::string(app));
    dropped[found->id] = names;
    write_dropped(this->_identity, dropped);
    list.devices.insert_or_assign(found->id, x::xid::Entry{std::move(found->certificate), std::move(found->name), std::move(found->scopes)});
    write_own(this->_identity, this->_lease, std::move(list));
    return true;
}

void x::xid::Store::renew(void)
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const x::xid::detail::FolderLock lock(this->_identity.home());
    const std::shared_ptr<const Loaded> loaded = load(this->_identity, this->_lease);

    if (loaded->state != x::xid::StoreState::Ok) return;
    if (loaded->own.expires - now_seconds() >= static_cast<std::int64_t>(this->_lease.count()) / 2) return;
    write_own(this->_identity, this->_lease, loaded->own);
}

/* exchange of lists */
_nodiscard x::xid::Versions x::xid::Store::versions(void) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const std::shared_ptr<const Loaded> loaded = current(this->_identity, this->_lease, this->_loaded);
    x::xid::Versions held;

    for (const auto& [issuer, version]: read_floors(this->_identity)) {
        const bool own = issuer == this->_identity.id();

        if (own && loaded->state != x::xid::StoreState::Ok) continue; // an old list is not spread
        if (is_id(issuer) && std::filesystem::exists(list_file(this->_identity, issuer))) held.emplace(issuer, version);
    }
    return held;
}

_nodiscard std::vector<x::xid::SignedList> x::xid::Store::newer(const x::xid::Versions& versions) const
{
    std::vector<x::xid::SignedList> found;

    for (const auto& [issuer, version]: this->versions()) {
        const auto theirs = versions.find(issuer);

        if (theirs != versions.end() && theirs->second >= version) continue;

        std::optional<x::xid::SignedList> document = this->document(issuer);

        if (document) found.push_back(std::move(*document));
    }
    return found;
}

_nodiscard std::optional<x::xid::SignedList> x::xid::Store::document(std::string_view issuer) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    if (!is_id(issuer)) return std::nullopt; // it names a file
    return read_document(this->_identity, issuer);
}

_nodiscard bool x::xid::Store::accept(const x::xid::SignedList& document)
{
    if (document.payload.size() > X_XID_LIST_MAX) return false;

    // Read before any signature, only to know whose key to check it with: anyone can put anything there
    const std::optional<x::app::Value> value = x::xid::detail::parse_object(document.payload, X_XID_LIST_MAX);

    if (!value || !value->contains("issuer") || !(*value)["issuer"].is_string()) return false;

    const std::string issuer = (*value)["issuer"].get<std::string>();

    if (!is_id(issuer) || issuer == this->_identity.id()) return false;

    const std::lock_guard<std::mutex> guard(this->_lock);
    const x::xid::detail::FolderLock lock(this->_identity.home());
    const std::shared_ptr<const Loaded> loaded = load(this->_identity, this->_lease);

    if (loaded->state != x::xid::StoreState::Ok) return false;

    const auto entry = loaded->own.devices.find(issuer);

    if (entry == loaded->own.devices.end() || loaded->own.revoked.contains(issuer)) return false;

    const bool trusted = has_scope(entry->second, X_XID_SCOPE_TRUST);

    if (!trusted && !has_scope(entry->second, X_XID_SCOPE_INTRO)) return false;

    const std::optional<x::xid::List> list = x::xid::open_list(document, entry->second.certificate);
    const std::uint64_t floor = floor_of(read_floors(this->_identity), issuer);

    // The same version again only when its file is gone
    if (!list || list->version < floor || (list->version == floor && std::filesystem::exists(list_file(this->_identity, issuer)))) return false;

    // Its revocations become ours before it is saved: cut between the two, the list is taken again
    if (trusted) {
        x::xid::List own = loaded->own;
        bool news = false;

        for (const auto& [id, when]: list->revoked) {
            if (id == this->_identity.id() || !own.revoked.try_emplace(id, when).second) continue;
            own.devices.erase(id);
            news = true;
        }
        if (news) write_own(this->_identity, this->_lease, std::move(own));
    }

    write_document(this->_identity, issuer, document);

    Floors floors = read_floors(this->_identity);
    Floors arrivals = read_arrivals(this->_identity);

    floors[issuer] = list->version;
    write_floors(this->_identity, floors);
    arrivals[issuer] = static_cast<std::uint64_t>(now_seconds());
    x::app::write_file(this->_identity.home() / "store" / "seen.json", numbers_text(arrivals), x::app::Access::Private);
    bump(this->_identity);
    return true;
}

/* browsers paired before xid */
void x::xid::Store::grantWeb(std::string_view cookie, std::string_view name, const x::xid::Scopes& scopes)
{
    if (cookie.empty()) return;

    const std::lock_guard<std::mutex> guard(this->_lock);
    const x::xid::detail::FolderLock lock(this->_identity.home());
    x::app::Value web = read_web(this->_identity);
    const std::string id = web_id(cookie);
    const x::app::Value* known = web_find(web, id);
    const x::app::Value entry = web_entry(x::xid::clean_name(name), known ? web_scopes(*known) : x::xid::Scopes{}, scopes,
        known ? names_of(*known, "dropped") : std::set<std::string, std::less<>>{});

    web[id] = entry;
    write_web(this->_identity, web);
}

_nodiscard bool x::xid::Store::extendWeb(std::string_view cookie, const x::xid::Scopes& scopes)
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    if (cookie.empty() || current(this->_identity, this->_lease, this->_loaded)->state != x::xid::StoreState::Ok) return false;

    // Read under the lock: a browser revoked while the user was asked stays revoked
    const x::xid::detail::FolderLock lock(this->_identity.home());
    x::app::Value web = read_web(this->_identity);
    const std::string id = web_id(cookie);
    const x::app::Value* known = web_find(web, id);

    if (!known || web_scopes(*known).empty()) return false;

    const std::set<std::string, std::less<>> dropped = names_of(*known, "dropped");

    if (std::ranges::any_of(scopes, [&dropped](const std::string& scope) {return dropped.contains(app_of(scope));})) return false;

    const x::app::Value entry = web_entry(web_name(*known), web_scopes(*known), scopes, dropped);

    web[id] = entry;
    write_web(this->_identity, web);
    return true;
}

_nodiscard std::optional<x::xid::Device> x::xid::Store::web(std::string_view cookie) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    try {
        if (cookie.empty() || current(this->_identity, this->_lease, this->_loaded)->state != x::xid::StoreState::Ok) return std::nullopt;

        const x::app::Value web = read_web(this->_identity);
        const std::string id = web_id(cookie);
        const x::app::Value* known = web_find(web, id);

        if (!known || web_scopes(*known).empty()) return std::nullopt;
        return x::xid::Device{id, "", web_name(*known), web_scopes(*known), ""};
    } catch (const utils::exception::IException&) {
        return std::nullopt;
    }
}

_nodiscard bool x::xid::Store::allowsWeb(std::string_view cookie, std::string_view scope) const
{
    const std::optional<x::xid::Device> browser = this->web(cookie);

    return browser && browser->scopes.contains(std::string(scope));
}

_nodiscard std::vector<x::xid::Device> x::xid::Store::webDevices(void) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    std::vector<x::xid::Device> found;

    try {
        const x::app::Value web = read_web(this->_identity);

        for (const auto& [id, entry]: web.items()) {
            if (web_live(entry) && !web_scopes(entry).empty()) found.push_back({id, "", web_name(entry), web_scopes(entry), ""});
        }
    } catch (const utils::exception::IException&) {
        found.clear();
    }
    return found;
}

void x::xid::Store::setWebScopes(std::string_view id, const x::xid::Scopes& scopes)
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const x::xid::detail::FolderLock lock(this->_identity.home());
    x::app::Value web = read_web(this->_identity);
    const std::string key(id);
    x::xid::Scopes kept;

    if (!web_find(web, key)) return;
    for (const std::string& scope: scopes) {
        if (web_scope(scope)) kept.insert(scope);
    }
    if (kept.empty()) {
        web.erase(key);
    } else {
        std::set<std::string, std::less<>> dropped = names_of(web[key], "dropped");

        for (const std::string& scope: kept) dropped.erase(app_of(scope));
        web[key]["scopes"] = kept;
        web[key]["dropped"] = dropped;
    }
    write_web(this->_identity, web);
}

_nodiscard bool x::xid::Store::dropWeb(std::string_view id, std::string_view app)
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const x::xid::detail::FolderLock lock(this->_identity.home());
    x::app::Value web = read_web(this->_identity);
    const std::string key(id);
    const x::app::Value* entry = web_find(web, key);

    if (entry == nullptr) return false;

    x::xid::Scopes scopes = web_scopes(*entry);

    if (!drop_app(scopes, app)) return false;

    std::set<std::string, std::less<>> dropped = names_of(*entry, "dropped");

    dropped.insert(std::string(app));
    web[key]["scopes"] = scopes;
    web[key]["dropped"] = dropped;
    write_web(this->_identity, web);
    return true;
}

_nodiscard bool x::xid::Store::droppedWeb(std::string_view id, std::string_view app) const
{
    const std::lock_guard<std::mutex> guard(this->_lock);

    try {
        const x::app::Value web = read_web(this->_identity);
        const x::app::Value* known = web_find(web, std::string(id));

        return known != nullptr && names_of(*known, "dropped").contains(app);
    } catch (const utils::exception::IException&) {
        return true;
    }
}

void x::xid::Store::revokeWeb(std::string_view id)
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const x::xid::detail::FolderLock lock(this->_identity.home());
    x::app::Value web = read_web(this->_identity);

    if (web.erase(std::string(id)) == 0) return;
    write_web(this->_identity, web);
}

/* news */
// Of the generation and of the lists still believed: a lease which ends is news too
_nodiscard static std::uint64_t mark(const Loaded& loaded, const std::string& generation)
{
    std::string text = generation;

    for (const x::xid::detail::Received& received: loaded.received) {
        if (received.until > now_seconds()) text += received.list.issuer;
    }
    return std::hash<std::string>{}(text);
}

_nodiscard bool x::xid::Store::changed(void)
{
    const std::lock_guard<std::mutex> guard(this->_lock);
    const std::uint64_t seen = mark(*current(this->_identity, this->_lease, this->_loaded), read_generation(this->_identity));

    return std::exchange(this->_seen, seen) != seen;
}

/* constructor */
_cold x::xid::Store::Store(x::xid::Identity& identity, const std::chrono::seconds lease)
: _identity{identity}, _lease{lease}
{
    x::app::make_private_folder(identity.home() / "store");
    {
        const x::xid::detail::FolderLock lock(identity.home());

        // Never written over one which is there but can't be read, nor when a floor tells there was one
        if (!std::filesystem::exists(list_file(identity, identity.id())) && floor_of(read_floors(identity), identity.id()) == 0) {
            write_own(identity, lease, {});
        }
    }
    (void)this->changed();
}
