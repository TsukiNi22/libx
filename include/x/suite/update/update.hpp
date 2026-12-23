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
##  @file update.hpp

File Description:
##  Signed update check: verified before use, nothing installed
\**************************************************************/

#ifndef X_SUITE_UPDATE_H
    #define X_SUITE_UPDATE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "fetch.hpp"        // x::suite::Fetch, curl_fetch
    #include "feed.hpp"         // x::suite::Feed, x::suite::Asset
    #include <filesystem>       // std::filesystem::path
    #include <string>           // std::string

namespace x::suite { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct FeedSource {
    std::string url; // of the feed, its signature at url + ".sig"
    std::string publicKey; // Ed25519, PEM: built in the application, never downloaded
    std::filesystem::path state = {}; // keeps the sequence of the last feed accepted, empty: not kept
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Nothing of the feed is read before its signature is verified
// Throws Read: not reachable, Encryption: bad signature, expired or older than the last one, Parser: invalid feed, InvalidArgument: unusable key
_nodiscard x::suite::Feed fetch_feed(const x::suite::FeedSource& source, const x::suite::Fetch& fetch = x::suite::curl_fetch());

// Written only when size and digest match those of the verified feed. Installs and runs nothing
// Throws Read: not reachable, Encryption: not the published file, Write
void download_asset(const x::suite::Asset& asset, const std::filesystem::path& file, const x::suite::Download& download = x::suite::curl_download());

} // namespace end

#endif /* X_SUITE_UPDATE_H */
