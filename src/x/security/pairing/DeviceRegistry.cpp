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
##  @file DeviceRegistry.cpp

File Description:
##  Known devices of a host: trusted, banned, secrets and banned addresses, in a signed file
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/DeviceRegistry.hpp"
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/app/settings/access.hpp"
#include "x/app/paths/files.hpp"
#include <algorithm>

_nodiscard static std::int64_t integer_of(const x::app::Value& object, const char* key)
{
    const auto it = object.find(key);

    return it != object.end() && it->is_number() ? it->get<std::int64_t>() : 0;
}

_nodiscard static bool flag_of(const x::app::Value& object, const char* key)
{
    const auto it = object.find(key);

    return it != object.end() && it->is_boolean() && it->get<bool>();
}

_nodiscard static x::app::Value device_value(const x::security::Device& device)
{
    return {
        {"id", device.id},
        {"name", device.name},
        {"kind", device.kind},
        {"os", device.os},
        {"address", device.address},
        {"secret", x::security::to_hex(device.secret)},
        {"trusted", device.trusted},
        {"banned", device.banned},
        {"banReason", device.banReason},
        {"since", device.since},
        {"seen", device.seen},
        {"sessions", device.sessions},
    };
}

_nodiscard static x::security::Device device_of(const x::app::Value& value)
{
    x::security::Device device;

    device.id = x::app::string_member(value, "id");
    device.name = x::app::string_member(value, "name");
    device.kind = x::app::string_member(value, "kind");
    device.os = x::app::string_member(value, "os");
    device.address = x::app::string_member(value, "address");
    device.secret = x::security::from_hex(x::app::string_member(value, "secret")).value_or("");
    device.trusted = flag_of(value, "trusted");
    device.banned = flag_of(value, "banned");
    device.banReason = x::app::string_member(value, "banReason");
    device.since = integer_of(value, "since");
    device.seen = integer_of(value, "seen");
    device.sessions = static_cast<int>(integer_of(value, "sessions"));
    return device;
}

_nodiscard std::string_view x::security::plain_address(std::string_view address)
{
    if (address.starts_with("::ffff:") && address.find('.') != std::string_view::npos) address.remove_prefix(7);
    return address;
}

_nodiscard std::int64_t x::security::DeviceRegistry::milliseconds_(void) const
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(this->_now().time_since_epoch()).count();
}

void x::security::DeviceRegistry::save_(void)
{
    x::app::Value devices = x::app::Value::array();
    x::app::Value addresses = x::app::Value::array();

    for (const x::security::Device& device: this->_devices) devices.push_back(device_value(device));
    for (const x::security::AddressBan& ban: this->_addresses) {
        addresses.push_back({{"address", ban.address}, {"reason", ban.reason}, {"since", ban.since}, {"until", ban.until}});
    }

    const x::app::Value content = {{"devices", std::move(devices)}, {"addresses", std::move(addresses)}};
    const x::app::Value file = {{"content", content}, {"mac", x::security::to_hex(x::security::hmac_sha256(this->_key, content.dump(-1, ' ', false, x::app::Value::error_handler_t::replace)))}};

    x::app::write_file(this->_file, file.dump(4, ' ', false, x::app::Value::error_handler_t::replace) + "\n", x::app::Access::Private);
}

void x::security::DeviceRegistry::load(void)
{
    {
        const std::lock_guard lock(this->_lock);

        this->_devices.clear();
        this->_addresses.clear();
        this->_tampered = false;

        const std::optional<std::string> text = x::app::read_file(this->_file, 16 * 1024 * 1024);

        if (!text) return;

        const x::app::Value file = x::app::Value::parse(*text, nullptr, false);
        const x::app::Value content = file.is_object() && file.contains("content") && file["content"].is_object() ? file["content"] : x::app::Value::object();
        const std::string mac = file.is_object() ? x::app::string_member(file, "mac") : "";
        const std::string expected = x::security::to_hex(x::security::hmac_sha256(this->_key, content.dump(-1, ' ', false, x::app::Value::error_handler_t::replace)));

        this->_tampered = !x::security::constant_equal(mac, expected);

        const auto devices = content.find("devices");
        const auto addresses = content.find("addresses");

        if (devices != content.end() && devices->is_array()) {
            for (const x::app::Value& value: *devices) {
                if (!value.is_object()) continue;

                x::security::Device device = device_of(value);

                // A forged file opens no door: only its bans are kept
                if (this->_tampered) {
                    if (!device.banned) continue;
                    device.trusted = false;
                    device.secret.clear();
                }
                this->_devices.push_back(std::move(device));
            }
        }
        if (addresses != content.end() && addresses->is_array()) {
            for (const x::app::Value& value: *addresses) {
                if (!value.is_object()) continue;
                this->_addresses.push_back({x::app::string_member(value, "address"), x::app::string_member(value, "reason"), integer_of(value, "since"), integer_of(value, "until")});
            }
        }
        if (!this->_tampered) return;
        this->save_();
    }
    if (this->_listener) this->_listener();
}

_nodiscard std::optional<x::security::Device> x::security::DeviceRegistry::find(std::string_view id) const
{
    const std::lock_guard lock(this->_lock);

    if (id.empty()) return std::nullopt;
    for (const x::security::Device& device: this->_devices)
        if (device.id == id) return device;
    return std::nullopt;
}

void x::security::DeviceRegistry::upsert(const x::security::Device& device)
{
    std::function<void(void)> listener;

    {
        const std::lock_guard lock(this->_lock);
        const auto it = std::find_if(this->_devices.begin(), this->_devices.end(), [&](const x::security::Device& known) {return known.id == device.id;});

        if (device.id.empty()) return;
        if (it != this->_devices.end()) *it = device;
        else this->_devices.push_back(device);
        this->save_();
        listener = this->_listener;
    }
    if (listener) listener();
}

bool x::security::DeviceRegistry::edit_(std::string_view id, const std::function<void(x::security::Device&)>& change)
{
    std::function<void(void)> listener;

    {
        const std::lock_guard lock(this->_lock);
        const auto it = std::find_if(this->_devices.begin(), this->_devices.end(), [&](const x::security::Device& known) {return known.id == id;});

        if (id.empty() || it == this->_devices.end()) return false;
        change(*it);
        this->save_();
        listener = this->_listener;
    }
    if (listener) listener();
    return true;
}

void x::security::DeviceRegistry::remove(std::string_view id)
{
    std::function<void(void)> listener;

    {
        const std::lock_guard lock(this->_lock);

        if (std::erase_if(this->_devices, [&](const x::security::Device& known) {return known.id == id;}) == 0) return;
        this->save_();
        listener = this->_listener;
    }
    if (listener) listener();
}

void x::security::DeviceRegistry::setTrusted(std::string_view id, const bool trusted)
{
    (void)this->edit_(id, [trusted](x::security::Device& device) {
        device.trusted = trusted;
        if (!trusted) device.secret.clear();
    });
}

void x::security::DeviceRegistry::ban(std::string_view id, std::string reason)
{
    (void)this->edit_(id, [&reason](x::security::Device& device) {
        device.banned = true;
        device.trusted = false;
        device.secret.clear();
        device.banReason = reason;
    });
}

void x::security::DeviceRegistry::unban(std::string_view id)
{
    (void)this->edit_(id, [](x::security::Device& device) {
        device.banned = false;
        device.banReason.clear();
    });
}

void x::security::DeviceRegistry::touch(std::string_view id, std::string_view address)
{
    const std::int64_t now = this->milliseconds_();

    (void)this->edit_(id, [&](x::security::Device& device) {
        device.seen = now;
        device.address = x::security::plain_address(address);
        ++device.sessions;
    });
}

_nodiscard bool x::security::DeviceRegistry::isBanned(std::string_view id) const
{
    const std::optional<x::security::Device> device = this->find(id);

    return device && device->banned;
}

void x::security::DeviceRegistry::banAddress(std::string_view address, std::string reason, const std::chrono::seconds duration)
{
    std::function<void(void)> listener;

    {
        const std::lock_guard lock(this->_lock);
        const std::string plain(x::security::plain_address(address));
        const std::int64_t now = this->milliseconds_();
        const std::int64_t until = duration.count() > 0 ? now + std::chrono::duration_cast<std::chrono::milliseconds>(duration).count() : 0;

        std::erase_if(this->_addresses, [&](const x::security::AddressBan& ban) {return ban.address == plain;});
        this->_addresses.push_back({plain, std::move(reason), now, until});
        this->save_();
        listener = this->_listener;
    }
    if (listener) listener();
}

void x::security::DeviceRegistry::unbanAddress(std::string_view address)
{
    std::function<void(void)> listener;

    {
        const std::lock_guard lock(this->_lock);
        const std::string_view plain = x::security::plain_address(address);

        if (std::erase_if(this->_addresses, [&](const x::security::AddressBan& ban) {return ban.address == plain;}) == 0) return;
        this->save_();
        listener = this->_listener;
    }
    if (listener) listener();
}

_nodiscard std::optional<x::security::AddressBan> x::security::DeviceRegistry::addressBan(std::string_view address) const
{
    const std::lock_guard lock(this->_lock);
    const std::string_view plain = x::security::plain_address(address);

    for (const x::security::AddressBan& ban: this->_addresses)
        if (ban.address == plain && (ban.until == 0 || ban.until > this->milliseconds_())) return ban;
    return std::nullopt;
}

_nodiscard std::vector<x::security::Device> x::security::DeviceRegistry::devices(void) const
{
    const std::lock_guard lock(this->_lock);

    return this->_devices;
}

_nodiscard std::vector<x::security::AddressBan> x::security::DeviceRegistry::addresses(void) const
{
    const std::lock_guard lock(this->_lock);

    return this->_addresses;
}

_nodiscard bool x::security::DeviceRegistry::wasTampered(void) const
{
    const std::lock_guard lock(this->_lock);

    return this->_tampered;
}

void x::security::DeviceRegistry::setListener(std::function<void(void)> listener)
{
    const std::lock_guard lock(this->_lock);

    this->_listener = std::move(listener);
}

x::security::DeviceRegistry::DeviceRegistry(const std::filesystem::path& folder, x::security::Clock now)
: _file{folder / "devices.json"}, _now{std::move(now)}
{
    const std::filesystem::path keyFile = folder / "registry.key";

    x::app::make_private_folder(folder);
    this->_key = x::app::read_file(keyFile, 4096).value_or("");
    if (this->_key.size() == 32) return;
    this->_key = x::security::random_bytes(32);
    x::app::write_file(keyFile, this->_key, x::app::Access::Private);
}
