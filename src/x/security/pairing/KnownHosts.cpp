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
##  @file KnownHosts.cpp

File Description:
##  Hosts a client paired with: their pinned certificate and the secret of this device
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/KnownHosts.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/app/settings/access.hpp"
#include "x/app/paths/files.hpp"

_nodiscard static x::app::Value read_hosts(const std::filesystem::path& file)
{
    const std::optional<std::string> text = x::app::read_file(file, 4 * 1024 * 1024);

    if (!text) return x::app::Value::object();

    x::app::Value hosts = x::app::Value::parse(*text, nullptr, false);

    return hosts.is_object() ? hosts : x::app::Value::object();
}

_nodiscard std::optional<x::security::KnownHost> x::security::KnownHosts::find(std::string_view key) const
{
    const x::app::Value hosts = read_hosts(this->_file);
    const auto it = hosts.find(std::string(key));

    if (it == hosts.end() || !it->is_object()) return std::nullopt;

    x::security::KnownHost host;
    const auto last = it->find("last");

    host.name = x::app::string_member(*it, "name");
    host.fingerprint = x::app::string_member(*it, "fingerprint");
    host.device = x::app::string_member(*it, "device");
    host.secret = x::app::string_member(*it, "secret");
    host.last = last != it->end() && last->is_number() ? last->get<std::int64_t>() : 0;
    return host;
}

void x::security::KnownHosts::remember(std::string_view key, const x::security::KnownHost& host)
{
    x::app::Value hosts = read_hosts(this->_file);
    x::app::Value& entry = hosts[std::string(key)];

    if (!entry.is_object()) entry = x::app::Value::object();
    if (!host.name.empty()) entry["name"] = host.name;
    if (!host.fingerprint.empty()) entry["fingerprint"] = host.fingerprint;
    if (!host.device.empty()) entry["device"] = host.device;
    if (!host.secret.empty()) entry["secret"] = host.secret;
    if (host.last != 0) entry["last"] = host.last;
    x::app::write_file(this->_file, hosts.dump(4, ' ', false, x::app::Value::error_handler_t::replace) + "\n", x::app::Access::Private);
}

void x::security::KnownHosts::forget(std::string_view key)
{
    x::app::Value hosts = read_hosts(this->_file);

    if (hosts.erase(std::string(key)) == 0) return;
    x::app::write_file(this->_file, hosts.dump(4, ' ', false, x::app::Value::error_handler_t::replace) + "\n", x::app::Access::Private);
}

_nodiscard std::vector<std::string> x::security::KnownHosts::keys(void) const
{
    const x::app::Value hosts = read_hosts(this->_file);
    std::vector<std::string> keys;

    for (const auto &[key, _]: hosts.items()) keys.push_back(key);
    return keys;
}

_nodiscard x::security::Pin x::security::KnownHosts::pin(std::string_view key, std::string_view fingerprint) const
{
    const std::optional<x::security::KnownHost> host = this->find(key);

    if (!host || host->fingerprint.empty()) return x::security::Pin::Unknown;

    const std::optional<x::security::Bytes> pinned = x::security::from_hex(host->fingerprint);

    return pinned && x::security::constant_equal(*pinned, fingerprint) ? x::security::Pin::Match : x::security::Pin::Mismatch;
}

_nodiscard std::string x::security::KnownHosts::key(std::string_view host, const std::uint16_t port)
{
    return std::string(host) + ":" + std::to_string(port);
}
