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
##  @file SecretStore.hpp

File Description:
##  Secrets of an application: keyring of the system, else a private file
\**************************************************************/

#ifndef X_SECURITY_SECRETSTORE_H
    #define X_SECURITY_SECRETSTORE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <string>           // std::string
    #include <mutex>            // std::mutex

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class SecretBackend {
    Keyring,       // Secret Service (secret-tool)
    ProtectedFile, // file whose values are encrypted for the user (Windows DPAPI)
    File,          // file readable by the user only (0600)
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Keyring entries: application=<app>, <attribute>=<name>
 * File: <folder>/credentials.json, {"<name>": "<secret>"}. Read when the keyring doesn't know the name
*/
class SecretStore {
    private:
        std::string _app;
        std::filesystem::path _file;
        std::string _attribute; // name of the keyring attribute holding the name of a secret
        bool _keyring = false;
        std::mutex _lock;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::optional<std::string> get(std::string_view name); // throws Read on a broken file
        void set(std::string_view name, std::string_view secret); // throws Write
        void remove(std::string_view name); // from the keyring and from the file
        _nodiscard x::security::SecretBackend backend(void) const; // where set() writes

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::filesystem::path& file(void) const {return this->_file;};

        // ---------- Constructor --------- //
        SecretStore(std::string app, const std::filesystem::path& folder, std::string attribute = "provider", const std::optional<bool> keyring = std::nullopt); // nullopt: the keyring when there is one
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard bool keyring_available(void); // secret-tool and a session bus

} // namespace end

#endif /* X_SECURITY_SECRETSTORE_H */
