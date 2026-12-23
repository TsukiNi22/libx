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
##  @file key.hpp

File Description:
##  Public key and address of the signed release feeds of the suite
\**************************************************************/

#ifndef X_SUITE_KEY_H
    #define X_SUITE_KEY_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _nodiscard
    #include "update.hpp"       // x::suite::FeedSource
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <utility>          // std::move
    #include <string>           // std::string

namespace x::suite { // namespace start

//----------------------------------------------------------------//
/* DEFINE */

// Of ci/update-ed25519.pub.pem: the private key only exists as a secret of the release workflow
inline constexpr std::string_view UPDATE_PUBLIC_KEY =
    "-----BEGIN PUBLIC KEY-----\n"
    "MCowBQYDK2VwAyEAAsJW60FVY//bdqBwyblH3W6iewIGkIs4HQzawTQsXMk=\n"
    "-----END PUBLIC KEY-----\n";

//----------------------------------------------------------------//
/* PROTOTYPE */

// The feed of the last release of an application of the suite (its repository name); `state` of FeedSource
_cold _nodiscard inline x::suite::FeedSource suite_feed(std::string_view app, std::filesystem::path state)
{
    return {
        "https://github.com/TsukiNi22/" + std::string(app) + "/releases/latest/download/updates.json",
        std::string(UPDATE_PUBLIC_KEY),
        std::move(state)
    };
}

} // namespace end

#endif /* X_SUITE_KEY_H */
