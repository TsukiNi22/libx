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
##  @file feed.hpp

File Description:
##  Release feed of the suite: what it publishes and what is newer here
\**************************************************************/

#ifndef X_SUITE_FEED_H
    #define X_SUITE_FEED_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/settings/access.hpp" // x::app::Value
    #include "../status/Status.hpp"      // x::suite::Status
    #include <string_view>               // std::string_view
    #include <optional>                  // std::optional
    #include <cstdint>                   // std::uint64_t, std::int64_t
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace x::suite { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Asset {
    std::string name; // file name, no folder
    std::string url; // https only
    std::string sha256; // 64 lower case hexadecimal digits
    std::uint64_t size = 0; // bytes, <= 1 GiB
};

struct Release {
    std::string name; // of the application, as in its manifest
    std::string version;
    std::string notes; // empty: none
    std::vector<x::suite::Asset> assets; // empty: installed by the package manager
};

struct Feed {
    std::int64_t generated = 0; // unix time, seconds
    std::int64_t expires = 0; // unix time, seconds: refused after it
    std::uint64_t sequence = 0; // grows with each publication: an older feed is refused
    std::vector<x::suite::Release> apps;
};

struct Offer {
    std::string installed; // version on this computer
    x::suite::Release release; // newer
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// {"format": 1, "generated": n, "expires": n, "sequence": n,
//  "apps": [{"name", "version", "notes"?, "assets"?: [{"name", "url", "sha256", "size"}]}]}
// Throws Parser. Does not check any signature: fetch_feed (update.hpp) does before reading
_nodiscard x::suite::Feed read_feed(std::string_view text);

// One entry of "apps", by the rules of read_feed: {"name", "version", "notes"?, "assets"?}. Other members ignored
// Throws Parser
_nodiscard x::suite::Release read_release(const x::app::Value& value);

// The release of the feed newer than the installed version, nullopt: none
_nodiscard std::optional<x::suite::Release> find_update(const x::suite::Feed& feed, std::string_view name, std::string_view installed);
_nodiscard std::vector<x::suite::Offer> find_offers(const x::suite::Feed& feed, const std::vector<x::suite::Status>& statuses); // installed applications only

} // namespace end

#endif /* X_SUITE_FEED_H */
