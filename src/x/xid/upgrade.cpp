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
##  @file upgrade.cpp

File Description:
##  Upgrade of a pairing made before xid, and the ones still to close
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/app/paths/files.hpp"
#include "x/xid/upgrade.hpp"
#include "x/app/system.hpp"
#include "common.hpp"
#include <algorithm>

//----------------------------------------------------------------//
/* DEFINE */
#define X_XID_UPGRADE_TYPE "xid-upgrade"
#define X_XID_UPGRADE_VERSION 1
#define X_XID_SECRET_MIN 16             // bytes of an old secret
#define X_XID_NONCE_SIZE 32
#define X_XID_USED_MAX (4 * 1024 * 1024) // bytes of the file of the used secrets
#define X_XID_OLD_MAX (1024 * 1024)      // bytes of the file of the old pairings
#define X_XID_OLD_RECORDS 256            // of one application

//----------------------------------------------------------------//
/* both sides */

_nodiscard static bool usable(const x::xid::UpgradeBinding& binding)
{
    return binding.app != "xid" && x::xid::valid_app_name(binding.app) && binding.secret.size() >= X_XID_SECRET_MIN
        && !binding.fingerprint.empty();
}

_nodiscard static std::string own_name(void)
{
    return x::xid::clean_name(x::app::host_name());
}

// "": absent or not a text
_nodiscard static std::string text_of(const x::app::Value& message, const char* name)
{
    const x::app::Value::const_iterator found = message.find(name);

    return found != message.end() && found->is_string() ? found->get<std::string>() : std::string();
}

_nodiscard static bool is_step(const x::app::Value& message)
{
    return message.is_object() && text_of(message, "t") == X_XID_UPGRADE_TYPE;
}

struct Run {
    std::string theirs; // nonce of the device
    std::string ours; // nonce of the computer
    std::string device; // certificate
    std::string host; // certificate
    std::string deviceName;
    std::string hostName;
};

_nodiscard static std::string transcript_of(const x::xid::UpgradeBinding& binding, const Run& run)
{
    return x::xid::detail::canonical_text(x::app::Value::array({x::security::to_hex(binding.fingerprint), run.theirs, run.ours,
        run.device, run.host, binding.app, run.deviceName, run.hostName}));
}

// Signed by a side, and proven with the secret: never the same bytes for both
_nodiscard static std::string said_by(std::string_view side, std::string_view text)
{
    std::string said(side);

    said += '\0';
    said += text;
    return said;
}

_nodiscard static std::string proof_of(const x::xid::UpgradeBinding& binding, std::string_view side, std::string_view text)
{
    std::string said(X_XID_UPGRADE_DOMAIN);

    said += '\0';
    said += said_by(side, text);
    return x::security::to_hex(x::security::hmac_sha256(binding.secret, said));
}

_nodiscard static std::string signature_of(const x::xid::Identity& identity, std::string_view side, std::string_view text)
{
    return x::security::to_hex(identity.sign(X_XID_UPGRADE_DOMAIN, said_by(side, text)));
}

_nodiscard static bool proven(const x::xid::UpgradeBinding& binding, const x::app::Value& message, std::string_view certificate,
    std::string_view side, std::string_view text)
{
    const std::optional<x::security::Bytes> signature = x::security::from_hex(text_of(message, "signature"));

    return x::security::constant_equal(text_of(message, "proof"), proof_of(binding, side, text))
        && signature && x::xid::verify_signature(certificate, X_XID_UPGRADE_DOMAIN, said_by(side, text), *signature);
}

//----------------------------------------------------------------//
/* device side */

x::xid::UpgradeDevice::UpgradeDevice(x::xid::Store& store, x::xid::UpgradeBinding binding)
: _store{store}, _binding{std::move(binding)}
{ /* Nothing */ }

x::xid::UpgradeDevice::~UpgradeDevice()
{
    x::security::wipe(this->_binding.secret);
}

_nodiscard x::app::Value x::xid::UpgradeDevice::start(void)
{
    if (this->_step != 0 || !usable(this->_binding)) return {{"t", X_XID_UPGRADE_TYPE}};
    this->_step = 1;
    this->_nonce = x::security::random_id(X_XID_NONCE_SIZE);
    return {{"t", X_XID_UPGRADE_TYPE}, {"v", X_XID_UPGRADE_VERSION}, {"nonce", this->_nonce},
        {"cert", this->_store.identity().certificate()}, {"name", own_name()}};
}

_nodiscard std::optional<x::app::Value> x::xid::UpgradeDevice::finish(const x::app::Value& answer)
{
    if (this->_step != 1 || !is_step(answer)) return std::nullopt;
    this->_step = -1;

    const x::xid::Identity& identity = this->_store.identity();
    const Run run{this->_nonce, text_of(answer, "nonce"), identity.certificate(), text_of(answer, "cert"), own_name(), text_of(answer, "name")};
    const std::string host = x::xid::device_id(run.host);

    if (run.ours.size() != X_XID_NONCE_SIZE * 2 || host.empty() || host == identity.id() || this->_store.revoked(host)) return std::nullopt;

    const std::string transcript = transcript_of(this->_binding, run);

    if (!proven(this->_binding, answer, run.host, "host", transcript)) return std::nullopt;
    this->_host = host;
    this->_certificate = run.host;
    this->_step = 2;
    return x::app::Value{{"t", X_XID_UPGRADE_TYPE}, {"proof", proof_of(this->_binding, "device", transcript)},
        {"signature", signature_of(identity, "device", transcript)}};
}

_nodiscard bool x::xid::UpgradeDevice::done(const x::app::Value& result)
{
    if (this->_step != 2 || !is_step(result)) return false;
    this->_step = -1;

    const std::string name = text_of(result, "name");
    const std::string said = x::xid::detail::canonical_text(x::app::Value::array({this->_nonce, this->_host, name}));

    if (!x::security::constant_equal(text_of(result, "proof"), proof_of(this->_binding, "done", said))) return false;
    return !this->_store.add(this->_certificate, x::xid::clean_name(name), {X_XID_SCOPE_HOST}).empty();
}

//----------------------------------------------------------------//
/* computer side */

// The secrets already exchanged, by their hash: an application which kept one does not get a second device in
_nodiscard static std::string used_mark(const x::xid::UpgradeBinding& binding)
{
    return x::security::to_hex(x::security::sha256(said_by(X_XID_UPGRADE_DOMAIN, binding.secret)));
}

_nodiscard static x::app::Value read_used(const std::filesystem::path& home)
{
    const std::optional<std::string> text = x::app::read_file(home / "upgraded.json", X_XID_USED_MAX);
    std::optional<x::app::Value> value = text ? x::xid::detail::parse_object(*text, X_XID_USED_MAX) : std::nullopt;

    return value ? *value : x::app::Value::object();
}

_nodiscard static bool was_used(const std::filesystem::path& home, const x::xid::UpgradeBinding& binding)
{
    const x::xid::detail::FolderLock lock(home);

    return read_used(home).contains(used_mark(binding));
}

// false: somebody else took it meanwhile
_nodiscard static bool claim(const std::filesystem::path& home, const x::xid::UpgradeBinding& binding, const std::string& device)
{
    const x::xid::detail::FolderLock lock(home);
    x::app::Value used = read_used(home);
    const std::string mark = used_mark(binding);

    if (used.contains(mark)) return false;
    used[mark] = device;
    x::app::write_file(home / "upgraded.json", used.dump(), x::app::Access::Private);
    return true;
}

x::xid::UpgradeHost::UpgradeHost(x::xid::Store& store, x::xid::UpgradeBinding binding, x::xid::Scopes had)
: _store{store}, _binding{std::move(binding)}, _had{std::move(had)}
{ /* Nothing */ }

x::xid::UpgradeHost::~UpgradeHost()
{
    x::security::wipe(this->_binding.secret);
}

_nodiscard std::optional<x::app::Value> x::xid::UpgradeHost::answer(const x::app::Value& first)
{
    if (this->_step != 0 || !is_step(first)) return std::nullopt;
    this->_step = -1;

    const x::xid::Identity& identity = this->_store.identity();
    const std::string theirs = text_of(first, "nonce");
    const std::string certificate = text_of(first, "cert");
    const std::string device = x::xid::device_id(certificate);

    if (!usable(this->_binding) || theirs.size() != X_XID_NONCE_SIZE * 2 || device.empty() || device == identity.id()) return std::nullopt;
    if (this->_store.revoked(device) || was_used(identity.home(), this->_binding)) return std::nullopt;
    this->_theirs = theirs;
    this->_nonce = x::security::random_id(X_XID_NONCE_SIZE);
    this->_certificate = certificate;
    this->_request = {device, x::xid::clean_name(text_of(first, "name")), {}};

    const std::string prefix = this->_binding.app + ':';

    for (const std::string& scope: this->_had) {
        if (scope.starts_with(prefix) && x::xid::valid_scope(scope)) this->_request.scopes.insert(scope);
    }

    const Run run{this->_theirs, this->_nonce, this->_certificate, identity.certificate(), this->_request.name, own_name()};
    const std::string transcript = transcript_of(this->_binding, run);

    this->_step = 1;
    return x::app::Value{{"t", X_XID_UPGRADE_TYPE}, {"nonce", this->_nonce}, {"cert", run.host}, {"name", run.hostName},
        {"proof", proof_of(this->_binding, "host", transcript)}, {"signature", signature_of(identity, "host", transcript)}};
}

_nodiscard std::optional<x::xid::UpgradeRequest> x::xid::UpgradeHost::check(const x::app::Value& proof)
{
    if (this->_step != 1 || !is_step(proof)) return std::nullopt;
    this->_step = -1;

    const x::xid::Identity& identity = this->_store.identity();
    const Run run{this->_theirs, this->_nonce, this->_certificate, identity.certificate(), this->_request.name, own_name()};

    if (!proven(this->_binding, proof, this->_certificate, "device", transcript_of(this->_binding, run))) return std::nullopt;
    this->_step = 2;
    return this->_request;
}

_nodiscard x::app::Value x::xid::UpgradeHost::accept(void)
{
    if (this->_step != 2) return this->refuse();
    this->_step = -1;
    if (this->_store.revoked(this->_request.device) || !claim(this->_store.folder(), this->_binding, this->_request.device)) return this->refuse();
    if (this->_store.add(this->_certificate, this->_request.name, this->_request.scopes).empty()) return this->refuse();

    const std::string name = own_name();
    const std::string said = x::xid::detail::canonical_text(x::app::Value::array({this->_theirs, this->_store.identity().id(), name}));

    return {{"t", X_XID_UPGRADE_TYPE}, {"ok", true}, {"name", name}, {"proof", proof_of(this->_binding, "done", said)}};
}

_nodiscard x::app::Value x::xid::UpgradeHost::refuse(void) const
{
    return {{"t", X_XID_UPGRADE_TYPE}, {"ok", false}};
}

//----------------------------------------------------------------//
/* old pairings */

// {"<app>": {"records": {"<record>": {"name", "seen"}}, "closed": {"<record>": true}}}
_nodiscard static x::app::Value read_old(const std::filesystem::path& home)
{
    const std::optional<std::string> text = x::app::read_file(home / "old.json", X_XID_OLD_MAX);
    std::optional<x::app::Value> value = text ? x::xid::detail::parse_object(*text, X_XID_OLD_MAX) : std::nullopt;

    return value ? *value : x::app::Value::object();
}

// An object, whatever the file held
_nodiscard static x::app::Value object_of(const x::app::Value& value, std::string_view name)
{
    const x::app::Value::const_iterator found = value.find(name);

    return found != value.end() && found->is_object() ? *found : x::app::Value::object();
}

void x::xid::OldPairings::publish(std::string_view app, const std::vector<x::xid::OldPairing>& pairings)
{
    if (!x::xid::valid_app_name(app) || pairings.size() > X_XID_OLD_RECORDS) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Not a list of old pairings of an application");
    }

    const x::xid::detail::FolderLock lock(this->_home);
    x::app::Value all = read_old(this->_home);
    const x::app::Value before = object_of(object_of(all, app), "closed");
    x::app::Value records = x::app::Value::object();
    x::app::Value closed = x::app::Value::object();

    for (const x::xid::OldPairing& pairing: pairings) {
        if (pairing.record.empty() || pairing.record.size() > 128) continue;
        records[pairing.record] = {{"name", x::xid::clean_name(pairing.name)}, {"seen", pairing.lastSeen}};
        if (before.contains(pairing.record)) closed[pairing.record] = true; // still there: still to remove
    }
    all[std::string(app)] = {{"records", std::move(records)}, {"closed", std::move(closed)}};
    x::app::write_file(this->_home / "old.json", all.dump(-1, ' ', false, x::app::Value::error_handler_t::replace), x::app::Access::Private);
}

_nodiscard std::vector<x::xid::OldPairing> x::xid::OldPairings::list(void) const
{
    const x::xid::detail::FolderLock lock(this->_home);
    const x::app::Value all = read_old(this->_home);
    std::vector<x::xid::OldPairing> pairings;

    for (const auto& [app, held]: all.items()) {
        if (!held.is_object()) continue;

        const x::app::Value closed = object_of(held, "closed");
        const x::app::Value records = object_of(held, "records");

        for (const auto& [record, entry]: records.items()) {
            if (closed.contains(record) || !entry.is_object()) continue;

            const x::app::Value::const_iterator seen = entry.find("seen");

            pairings.push_back({app, record, x::xid::clean_name(text_of(entry, "name")),
                seen != entry.end() && seen->is_number_integer() ? seen->get<std::int64_t>() : 0});
        }
    }
    return pairings;
}

void x::xid::OldPairings::close(std::string_view app, std::string_view record)
{
    const x::xid::detail::FolderLock lock(this->_home);
    x::app::Value all = read_old(this->_home);
    x::app::Value held = object_of(all, app);

    if (!object_of(held, "records").contains(record)) return;
    held["closed"] = object_of(held, "closed");
    held["closed"][std::string(record)] = true;
    all[std::string(app)] = std::move(held);
    x::app::write_file(this->_home / "old.json", all.dump(-1, ' ', false, x::app::Value::error_handler_t::replace), x::app::Access::Private);
}

_nodiscard std::vector<std::string> x::xid::OldPairings::closed(std::string_view app) const
{
    const x::xid::detail::FolderLock lock(this->_home);
    const x::app::Value closed = object_of(object_of(read_old(this->_home), app), "closed");
    std::vector<std::string> records;

    for (const auto& [record, value]: closed.items()) records.push_back(record);
    return records;
}
