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
##  @file feed.cpp

File Description:
##  Signed release feed read and checked
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/suite/status/version.hpp"
#include "x/app/settings/access.hpp"
#include "x/suite/update/feed.hpp"
#include "x/suite/text.hpp"
#include <algorithm>

static constexpr std::uint64_t ASSET_LIMIT = 1024ULL * 1024 * 1024;
static constexpr std::size_t NOTES_LIMIT = 16 * 1024;

static void require(const bool condition, const std::string& what)
{
    if (!condition) throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "release feed: " + what);
}

static std::string text_of(const x::app::Value& object, const char* key)
{
    const x::app::Value::const_iterator it = object.find(key);

    require(it != object.end() && it->is_string(), std::string("no text \"") + key + "\"");
    return it->get<std::string>();
}

static const x::app::Value& list_of(const x::app::Value& object, const char* key)
{
    const x::app::Value::const_iterator it = object.find(key);

    require(it != object.end() && it->is_array(), std::string("no list \"") + key + "\"");
    return *it;
}

static x::suite::Asset asset_of(const x::app::Value& value)
{
    require(value.is_object(), "an asset is not an object");

    x::suite::Asset asset{text_of(value, "name"), text_of(value, "url"), text_of(value, "sha256"), 0};
    const x::app::Value::const_iterator size = value.find("size");

    require(x::suite::is_file_name(asset.name), "an asset name is not a file name");
    require(asset.url.starts_with("https://") && x::suite::is_line(asset.url) && asset.url.find(' ') == std::string::npos, asset.name + ": the address is not https");
    require(asset.sha256.size() == 64 && asset.sha256.find_first_not_of("0123456789abcdef") == std::string::npos, asset.name + ": not a sha256");
    require(size != value.end() && size->is_number_unsigned(), asset.name + ": no size");
    asset.size = size->get<std::uint64_t>();
    require(asset.size > 0 && asset.size <= ASSET_LIMIT, asset.name + ": size out of bounds");
    return asset;
}

x::suite::Release x::suite::read_release(const x::app::Value& value)
{
    require(value.is_object(), "an application is not an object");

    x::suite::Release release{text_of(value, "name"), text_of(value, "version"), "", {}};

    require(x::suite::is_file_name(release.name), "an application name is not a name");
    require(x::suite::find_version(release.version) == release.version, release.name + ": not a version");
    if (value.contains("notes")) {
        release.notes = text_of(value, "notes");
        require(release.notes.size() <= NOTES_LIMIT, release.name + ": notes too long");
        // Shown in a terminal: no escape sequence
        require(std::ranges::all_of(release.notes, [](const char c) {return static_cast<unsigned char>(c) >= ' ' ? c != 127 : c == '\n' || c == '\t';}), release.name + ": control character in the notes");
    }
    if (value.contains("assets")) {
        for (const x::app::Value& asset: list_of(value, "assets"))
            release.assets.push_back(asset_of(asset));
    }
    return release;
}

x::suite::Feed x::suite::read_feed(std::string_view text)
{
    const x::app::Value root = x::app::Value::parse(text, nullptr, false);
    x::suite::Feed feed;

    require(root.is_object(), "not a JSON object");
    require(root.contains("format") && root["format"] == 1, "unknown format");
    require(root.contains("generated") && root["generated"].is_number_unsigned(), "no generation time");
    feed.generated = root["generated"].get<std::int64_t>();
    require(root.contains("expires") && root["expires"].is_number_unsigned(), "no expiry time");
    feed.expires = root["expires"].get<std::int64_t>();
    require(feed.expires > feed.generated, "expired before being made");
    require(root.contains("sequence") && root["sequence"].is_number_unsigned(), "no sequence number");
    feed.sequence = root["sequence"].get<std::uint64_t>();

    for (const x::app::Value& app: list_of(root, "apps"))
        feed.apps.push_back(x::suite::read_release(app));
    return feed;
}

std::optional<x::suite::Release> x::suite::find_update(const x::suite::Feed& feed, std::string_view name, std::string_view installed)
{
    const std::vector<x::suite::Release>::const_iterator it = std::ranges::find(feed.apps, name, &x::suite::Release::name);

    if (it == feed.apps.end() || x::suite::compare_versions(it->version, installed) <= 0) return std::nullopt;
    return *it;
}

std::vector<x::suite::Offer> x::suite::find_offers(const x::suite::Feed& feed, const std::vector<x::suite::Status>& statuses)
{
    std::vector<x::suite::Offer> offers;

    for (const x::suite::Status& status: statuses) {
        if (!status.version.has_value()) continue;
        std::optional<x::suite::Release> release = x::suite::find_update(feed, status.name, *status.version);
        if (release.has_value()) offers.push_back({*status.version, std::move(*release)});
    }
    return offers;
}
