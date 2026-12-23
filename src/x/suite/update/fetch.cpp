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
##  @file fetch.cpp

File Description:
##  Download of the feed and of its assets
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include "x/app/process/Command.hpp"
#include "x/suite/update/fetch.hpp"
#include "x/app/paths/files.hpp"
#include "x/suite/text.hpp"
#include <system_error>
#include <filesystem>

// Written to `file`, which is left on a failure
static bool curl_to(const x::suite::CurlOptions& options, const std::string& url, const std::filesystem::path& file, const std::uint64_t limit)
{
    // Never an option of curl, never another protocol
    if (!url.starts_with("https://") || !x::suite::is_line(url)) return false;

    const x::app::CommandResult result = x::app::run_command(options.curl, {
        "--fail", "--silent", "--location", "--proto", "=https", "--proto-redir", "=https",
        "--max-filesize", std::to_string(limit), "--max-time", std::to_string(std::chrono::ceil<std::chrono::seconds>(options.timeout).count()),
        "--output", file.string(), "--", url
    }, {.timeout = options.timeout + std::chrono::seconds(5)});
    std::error_code error;

    // An older curl did not stop a download of an unknown size
    return result.code == 0 && std::filesystem::file_size(file, error) <= limit && !error;
}

static std::optional<std::string> fetch_content(const x::suite::CurlOptions& options, const std::string& url, const std::size_t limit)
{
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / ("x-fetch-" + x::security::random_id());
    const std::filesystem::path file = folder / "content";
    std::optional<std::string> content;
    std::error_code error;

    x::app::make_private_folder(folder);
    if (curl_to(options, url, file, limit)) content = x::app::read_file(file, limit);
    (void)std::filesystem::remove_all(folder, error);
    return content;
}

x::suite::Fetch x::suite::curl_fetch(const x::suite::CurlOptions& options)
{
    return [options](const std::string& url, const std::size_t limit) {return fetch_content(options, url, limit);};
}

x::suite::Download x::suite::curl_download(const x::suite::CurlOptions& options)
{
    return [options](const std::string& url, const std::filesystem::path& file, const std::uint64_t limit) {return curl_to(options, url, file, limit);};
}
