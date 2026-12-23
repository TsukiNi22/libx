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
##  @file Status.hpp

File Description:
##  Installed version, process and service of an application
\**************************************************************/

#ifndef X_SUITE_STATUS_H
    #define X_SUITE_STATUS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/settings/access.hpp" // x::app::Value
    #include "../manifest/Manifest.hpp"  // x::suite::Manifest
    #include <optional>                  // std::optional
    #include <chrono>                    // std::chrono::milliseconds
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace x::suite { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class ServiceState {
    None, // no service, or its unit is not installed
    Stopped,
    Active,
    Failed, // it gave up: crashed or did not start
};

//----------------------------------------------------------------//
/* STRUCT */
struct Status {
    std::string name;
    std::optional<std::string> version; // nullopt: not installed, or no answer to --version
    bool running = false;
    x::suite::ServiceState service = x::suite::ServiceState::None;
};

struct StatusOptions {
    std::string systemctl = "systemctl";
    std::chrono::milliseconds timeout{5000}; // of --version, then the program is killed
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Reads only: what the manifest does not give stays empty
_nodiscard x::suite::Status read_status(const x::suite::Manifest& manifest, const x::suite::StatusOptions& options = {});

/* report */
_nodiscard std::string status_text(const std::vector<x::suite::Status>& statuses); // one line per application
_nodiscard x::app::Value status_json(const std::vector<x::suite::Status>& statuses); // {"apps": [...]}

} // namespace end

#endif /* X_SUITE_STATUS_H */
