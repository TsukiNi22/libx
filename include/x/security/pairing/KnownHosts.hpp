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
##  @file KnownHosts.hpp

File Description:
##  Hosts a client paired with: their pinned certificate and the secret of this device
\**************************************************************/

#ifndef X_SECURITY_KNOWNHOSTS_H
    #define X_SECURITY_KNOWNHOSTS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <cstdint>          // std::int64_t, std::uint16_t
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Pin {
    Unknown,  // never paired
    Match,    // the certificate pinned
    Mismatch, // another certificate: refuse (only!)
};

//----------------------------------------------------------------//
/* STRUCT */
struct KnownHost {
    std::string name; // host name
    std::string fingerprint; // hexadecimal sha256 of its certificate
    std::string device; // id of this device on the host
    std::string secret; // hexadecimal, "" = not remembered
    std::int64_t last = 0; // last connection (ms)
};

//----------------------------------------------------------------//
/* CLASS */

// File (0600): {"host:port": {"name","fingerprint","device","secret","last"}}. Unknown keys are kept
class KnownHosts {
    private:
        std::filesystem::path _file;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::optional<x::security::KnownHost> find(std::string_view key) const;
        void remember(std::string_view key, const x::security::KnownHost& host); // empty fields keep the stored ones
        void forget(std::string_view key);
        _nodiscard std::vector<std::string> keys(void) const;
        _nodiscard x::security::Pin pin(std::string_view key, std::string_view fingerprint) const; // raw fingerprint seen

        // ------------ Function ---------- //
        _nodiscard static std::string key(std::string_view host, const std::uint16_t port) {return std::string(host) + ":" + std::to_string(port);};

        // ---------- Constructor --------- //
        explicit KnownHosts(std::filesystem::path file): _file{std::move(file)} { /* Nothing */ };
};

} // namespace end

#endif /* X_SECURITY_KNOWNHOSTS_H */
