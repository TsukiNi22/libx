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
##  @file Manifest.hpp

File Description:
##  xsuite.toml, what an application tells the suite about itself
\**************************************************************/

#ifndef X_SUITE_MANIFEST_H
    #define X_SUITE_MANIFEST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/settings/access.hpp" // x::app::Value
    #include <filesystem>                // std::filesystem::path
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace x::suite { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// The checked content of a manifest, empty: not given
struct Manifest {
    std::string name;
    std::string summary;
    std::string repo; // https
    std::string docs; // https
    std::string changelog; // file of the repository
    std::string universe; // packages.linux: package of my-universe
    std::string windowsAsset; // packages.windows: file of the release
    std::string androidAsset; // packages.android: file of the release
    std::string program; // status.version is "<program> --version": nothing else is ever run
    std::string service; // status.service without ".service"
    std::string process; // status.process
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Every problem of the values of a manifest, empty: valid. Unknown keys are ignored
_nodiscard std::vector<std::string> check_manifest(const x::app::Value& values);

// Throws Parser with every problem of check_manifest
_nodiscard x::suite::Manifest read_manifest(const x::app::Value& values);

// Throws Read: no such file or unreadable, Parser: not TOML or invalid manifest
_nodiscard x::suite::Manifest load_manifest(const std::filesystem::path& file);

} // namespace end

#endif /* X_SUITE_MANIFEST_H */
