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
##  @file update.cpp

File Description:
##  Update check of an application
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/security/crypto/signature.hpp"
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/suite/update/update.hpp"
#include "x/app/paths/files.hpp"
#include <system_error>
#include <charconv>
#include <chrono>

static constexpr std::size_t FEED_LIMIT = 1024 * 1024;
static constexpr std::size_t SIGNATURE_LIMIT = 64; // Ed25519

// Refused when expired or older than the one already accepted, which an attacker could serve again
static void check_age(const x::suite::FeedSource& source, const x::suite::Feed& feed)
{
    const std::int64_t now = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    if (feed.expires <= now) throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "expired feed: " + source.url);
    if (source.state.empty()) return;

    const std::string kept = x::app::read_file(source.state, 64).value_or("");
    std::uint64_t last = 0;
    (void)std::from_chars(kept.data(), kept.data() + kept.size(), last); // unreadable: as never seen
    if (feed.sequence < last) throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "older feed than the last one: " + source.url);
    if (feed.sequence > last) x::app::write_file(source.state, std::to_string(feed.sequence));
}

static std::string obtain(const x::suite::Fetch& fetch, const std::string& url, const std::size_t limit)
{
    std::optional<std::string> content = fetch(url, limit);

    if (!content.has_value() || content->size() > limit)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "cannot download " + url);
    return std::move(*content);
}

x::suite::Feed x::suite::fetch_feed(const x::suite::FeedSource& source, const x::suite::Fetch& fetch)
{
    const std::string feed = obtain(fetch, source.url, FEED_LIMIT);
    const std::string signature = obtain(fetch, source.url + ".sig", SIGNATURE_LIMIT);

    if (!x::security::verify_signature(feed, signature, source.publicKey))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "bad signature: " + source.url);
    const x::suite::Feed read = x::suite::read_feed(feed);
    check_age(source, read);
    return read;
}

void x::suite::download_asset(const x::suite::Asset& asset, const std::filesystem::path& file, const x::suite::Download& download)
{
    // Beside the target, so it can be moved onto it once checked
    std::filesystem::path part = file;
    part += ".part-" + x::security::random_id();
    std::error_code error;

    if (file.has_parent_path()) (void)std::filesystem::create_directories(file.parent_path(), error);
    try {
        if (!download(asset.url, part, asset.size))
            throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "cannot download " + asset.url);
        if (std::filesystem::file_size(part, error) != asset.size || error || x::security::to_hex(x::security::sha256_file(part)) != asset.sha256)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Encryption, "not the published file: " + asset.url);
        x::app::move_file(part, file);
    } catch (...) {
        (void)std::filesystem::remove(part, error);
        throw;
    }
}
