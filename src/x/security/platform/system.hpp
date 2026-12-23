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
##  @file system.hpp

File Description:
##  Calls of the system behind x::security, one version per platform
\**************************************************************/

#ifndef X_SECURITY_PLATFORM_SYSTEM_H
    #define X_SECURITY_PLATFORM_SYSTEM_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <string>           // std::string

namespace x::security::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
/* keyring of the system */
_nodiscard bool keyring_available(void);
_nodiscard std::optional<std::string> keyring_get(const std::string& app, const std::string& attribute, const std::string& name);
_nodiscard bool keyring_set(const std::string& app, const std::string& attribute, const std::string& name, std::string_view secret);
void keyring_remove(const std::string& app, const std::string& attribute, const std::string& name);

/* values of the secrets file */
_nodiscard bool protects(void); // they are encrypted for the user
_nodiscard std::string protect(std::string_view plain); // throws Encryption
_nodiscard std::optional<std::string> unprotect(std::string_view stored); // nullopt: of another user or broken

} // namespace end

#endif /* X_SECURITY_PLATFORM_SYSTEM_H */
