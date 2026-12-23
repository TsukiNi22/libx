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
##  @file SecretStore.cpp

File Description:
##  Secrets of an application: keyring of the system, else a private file
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/SecretStore.hpp"
#include "x/security/platform/system.hpp"
#include "x/app/settings/access.hpp"
#include "x/app/paths/files.hpp"

_nodiscard static x::app::Value read_secrets(const std::filesystem::path& file)
{
    const std::optional<std::string> content = x::app::read_file(file, 4 * 1024 * 1024);

    if (!content) return x::app::Value::object();

    x::app::Value values = x::app::Value::parse(*content, nullptr, false);

    // Never written over: the secrets may still be recovered by hand
    if (!values.is_object()) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "Broken secrets file: " + file.string());
    return values;
}

_nodiscard std::optional<std::string> x::security::SecretStore::get(std::string_view name)
{
    const std::lock_guard lock(this->_lock);

    if (this->_keyring) {
        std::optional<std::string> secret = x::security::platform::keyring_get(this->_app, this->_attribute, std::string(name));

        if (secret) return secret;
    }

    const x::app::Value values = read_secrets(this->_file);
    const auto it = values.find(std::string(name));

    if (it == values.end() || !it->is_string()) return std::nullopt;

    std::optional<std::string> secret = x::security::platform::unprotect(it->get_ref<const std::string&>());

    if (!secret || secret->empty()) return std::nullopt;
    return secret;
}

void x::security::SecretStore::set(std::string_view name, std::string_view secret)
{
    const std::lock_guard lock(this->_lock);
    const bool stored = this->_keyring && x::security::platform::keyring_set(this->_app, this->_attribute, std::string(name), secret);

    x::app::Value values = read_secrets(this->_file);

    // Stored in the keyring: no older copy stays in the file
    if (stored) {
        if (values.erase(std::string(name)) == 0) return;
    } else {
        values[std::string(name)] = x::security::platform::protect(secret);
    }
    x::app::write_file(this->_file, values.dump(4) + "\n", x::app::Access::Private);
}

void x::security::SecretStore::remove(std::string_view name)
{
    const std::lock_guard lock(this->_lock);

    if (this->_keyring) x::security::platform::keyring_remove(this->_app, this->_attribute, std::string(name));

    x::app::Value values = read_secrets(this->_file);

    if (values.erase(std::string(name)) == 0) return;
    x::app::write_file(this->_file, values.dump(4) + "\n", x::app::Access::Private);
}

_nodiscard x::security::SecretBackend x::security::SecretStore::backend(void) const
{
    if (this->_keyring) return x::security::SecretBackend::Keyring;
    return x::security::platform::protects() ? x::security::SecretBackend::ProtectedFile : x::security::SecretBackend::File;
}

x::security::SecretStore::SecretStore(std::string app, const std::filesystem::path& folder, std::string attribute, const std::optional<bool> keyring)
: _app{std::move(app)}, _file{folder / "credentials.json"}, _attribute{std::move(attribute)}, _keyring{keyring.value_or(true) && x::security::platform::keyring_available()}
{
    /* Nothing */
}

_nodiscard bool x::security::keyring_available(void) // xstyle: ignore CPP-SINGLE-STATEMENT (platform call of a private header)
{
    return x::security::platform::keyring_available();
}
