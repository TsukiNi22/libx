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
##  @file DeviceRegistry.hpp

File Description:
##  Known devices of a host: trusted, banned, secrets and banned addresses, in a signed file
\**************************************************************/

#ifndef X_SECURITY_DEVICEREGISTRY_H
    #define X_SECURITY_DEVICEREGISTRY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "../crypto/bytes.hpp"  // x::security::Bytes
    #include "PairingCode.hpp"      // x::security::Clock
    #include <string_view>          // std::string_view
    #include <filesystem>           // std::filesystem::path
    #include <functional>           // std::function
    #include <optional>             // std::optional
    #include <cstdint>              // std::int64_t
    #include <chrono>               // std::chrono::seconds
    #include <string>               // std::string
    #include <vector>               // std::vector
    #include <mutex>                // std::mutex

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Device {
    std::string id; // random id given at the first successful authentication
    std::string name; // sent by the client ("Phone - Android (apk)")
    std::string kind; // gui | tty | web | apk
    std::string os; // sent by the client
    std::string address; // last one
    x::security::Bytes secret; // 32 bytes, HMAC key of the device authentication (only when remembered)
    bool trusted = false; // no code and no approval needed (proof of the secret)
    bool banned = false; // refused until a local unban
    std::string banReason;
    std::int64_t since = 0; // first seen (ms)
    std::int64_t seen = 0; // last seen (ms)
    int sessions = 0; // number of sessions opened
};

struct AddressBan {
    std::string address;
    std::string reason;
    std::int64_t since = 0; // ms
    std::int64_t until = 0; // ms, 0 = until a local unban
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * <folder>/devices.json (0600) = {"content": {"devices": [...], "addresses": [...]}, "mac": hex}
 * mac = HMAC-SHA256(<folder>/registry.key, compact content): a file changed by someone else than the host
 * is refused, only its bans are kept. Thread safe
*/
class DeviceRegistry {
    private:
        std::filesystem::path _file; // devices.json
        x::security::Bytes _key; // registry.key (32 bytes, 0600)
        std::vector<x::security::Device> _devices;
        std::vector<x::security::AddressBan> _addresses;
        bool _tampered = false; // the file did not match its mac at load
        x::security::Clock _now;
        std::function<void(void)> _listener; // after every save
        mutable std::mutex _lock;

        // ---------- Pre-Function -------- //
        void save_(void);
        bool edit_(std::string_view id, const std::function<void(x::security::Device&)>& change);

        // ------------ Function ---------- //
        _nodiscard std::int64_t milliseconds_(void) const {return std::chrono::duration_cast<std::chrono::milliseconds>(this->_now().time_since_epoch()).count();};

    public:
        // ---------- Pre-Function -------- //
        /* file */
        void load(void); // read and check the mac. Throws Read

        /* devices */
        _nodiscard std::optional<x::security::Device> find(std::string_view id) const;
        void upsert(const x::security::Device& device); // added, or updated by id
        void remove(std::string_view id);
        void setTrusted(std::string_view id, const bool trusted); // not trusted: the secret is dropped
        void ban(std::string_view id, std::string reason);
        void unban(std::string_view id); // LOCAL ONLY (the host checks the local presence before)
        void touch(std::string_view id, std::string_view address); // seen and sessions
        _nodiscard bool isBanned(std::string_view id) const;

        /* addresses */
        void banAddress(std::string_view address, std::string reason, const std::chrono::seconds duration = std::chrono::seconds(0)); // <= 0: until a local unban
        void unbanAddress(std::string_view address); // LOCAL ONLY
        _nodiscard std::optional<x::security::AddressBan> addressBan(std::string_view address) const; // expired bans ignored

        /* getter */
        _nodiscard std::vector<x::security::Device> devices(void) const;
        _nodiscard std::vector<x::security::AddressBan> addresses(void) const;
        _nodiscard bool wasTampered(void) const;
        void setListener(std::function<void(void)> listener);

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::filesystem::path& file(void) const {return this->_file;};

        // ---------- Constructor --------- //
        explicit DeviceRegistry(const std::filesystem::path& folder, x::security::Clock now = std::chrono::system_clock::now); // throws Write
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string_view plain_address(std::string_view address); // "::ffff:a.b.c.d" -> "a.b.c.d"

} // namespace end

#endif /* X_SECURITY_DEVICEREGISTRY_H */
