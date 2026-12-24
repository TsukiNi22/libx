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
##  @file launch.hpp

File Description:
##  Finding a browser, its private profile, its control
\**************************************************************/

#ifndef X_EYES_LAUNCH_H
    #define X_EYES_LAUNCH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>             // _nodiscard
    #include <x/eyes/browser/Browser.hpp>  // x::eyes::BrowserKind
    #include <x/app/environment.hpp>       // x::app::Environment
    #include <filesystem>                  // std::filesystem::path
    #include <optional>                    // std::optional
    #include <cstdint>                     // std::uint16_t
    #include <string>                      // std::string
    #include <vector>                      // std::vector

namespace x::eyes { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// `program` when given, else the installed one; nullopt: none found
_nodiscard std::optional<std::filesystem::path> find_browser(const x::eyes::BrowserKind kind, const std::filesystem::path& program,
    const x::app::Environment& environment = x::app::process_environment());
/*
 * Made private, the lock left by a browser that died removed, preferences written (no password nor card kept,
 * downloads folder). false: used by a running browser, or cannot be written
*/
_nodiscard bool prepare_profile(const x::eyes::BrowserKind kind, const std::filesystem::path& profile,
    const std::filesystem::path& downloads, std::string& error);
/*
 * Chromium: driven over its channel, no port. Firefox has no such way: a port it chooses at random, on the
 * loopback, its Origin check left as it is (a web page is refused)
*/
_nodiscard std::vector<std::string> browser_arguments(const x::eyes::BrowserKind kind, const std::filesystem::path& profile,
    const bool hidden, const bool fresh);
// The port of Firefox, written in its profile once it listens, nullopt: not yet
_nodiscard std::optional<std::uint16_t> read_port(const std::filesystem::path& profile);

} // namespace end

#endif /* X_EYES_LAUNCH_H */
