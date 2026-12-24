/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file installed.hpp

File Description:
##  An application installed by its setup.exe: not on the PATH, found by its uninstall entry
\**************************************************************/

#ifndef X_SUITE_INSTALLED_H
    #define X_SUITE_INSTALLED_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <string>           // std::string

namespace x::suite { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

struct InstalledApp {
    std::string version; // DisplayVersion, empty when not told
    std::filesystem::path folder; // InstallLocation
    std::filesystem::path menu; // its folder of the Start menu, empty when it has none
};

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * The "Add or remove programs" entry `name` (the name given to the setup): machine (64 bit view) then user.
 * nullopt: not installed that way, or not on Windows (a package is on the PATH)
*/
_cold _nodiscard std::optional<x::suite::InstalledApp> installed_app(std::string_view name);

} // namespace end

#endif /* X_SUITE_INSTALLED_H */
