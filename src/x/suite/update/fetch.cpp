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
#include <algorithm>
#include <cctype>

static constexpr std::size_t CONFIG_LIMIT = 4096; // what a standard input takes on every system

// A name then a value on one line: no second line of configuration, no "@file" read by curl
static bool is_header(std::string_view header)
{
    const std::size_t colon = header.find(':');

    if (colon == std::string_view::npos || colon == 0) return false;
    return std::ranges::all_of(header.substr(0, colon), [](const char c) {return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '-' || c == '_';})
        && std::ranges::none_of(header, [](const char c) {return static_cast<unsigned char>(c) < ' ' || c == 127;});
}

// The headers as lines of a curl configuration. The message of a refusal never holds the header: it may be a token
static std::string config_of(const std::vector<std::string>& headers)
{
    std::string config;

    for (const std::string& header: headers) {
        if (!is_header(header))
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "not a header: \"Name: value\" on one line");
        config += "header = \"";
        for (const char c: header) {
            if (c == '\\' || c == '"') config += '\\';
            config += c;
        }
        config += "\"\n";
    }
    if (config.size() > CONFIG_LIMIT)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "headers over 4096 bytes");
    return config;
}

// Written to `file`, which is left on a failure
static bool curl_to(const x::suite::CurlOptions& options, const std::string& config, const std::string& url,
    const std::filesystem::path& file, const std::uint64_t limit)
{
    // Never an option of curl, never another protocol
    if (!url.starts_with("https://") || !x::suite::is_line(url)) return false;

    std::vector<std::string> arguments = {"--fail", "--silent", "--location", "--proto", "=https", "--proto-redir", "=https",
        "--max-filesize", std::to_string(limit), "--max-time", std::to_string(std::chrono::ceil<std::chrono::seconds>(options.timeout).count())};

    if (!config.empty()) arguments.insert(arguments.end(), {"--config", "-"});
    arguments.insert(arguments.end(), {"--output", file.string(), "--", url});

    const x::app::CommandResult result = x::app::run_command(options.curl, arguments,
        {.input = config, .timeout = options.timeout + std::chrono::seconds(5)});
    std::error_code error;

    // An older curl did not stop a download of an unknown size
    return result.code == 0 && std::filesystem::file_size(file, error) <= limit && !error;
}

static std::optional<std::string> fetch_content(const x::suite::CurlOptions& options, const std::string& config,
    const std::string& url, const std::size_t limit)
{
    const std::filesystem::path folder = std::filesystem::temp_directory_path() / ("x-fetch-" + x::security::random_id());
    const std::filesystem::path file = folder / "content";
    std::optional<std::string> content;
    std::error_code error;

    x::app::make_private_folder(folder);
    if (curl_to(options, config, url, file, limit)) content = x::app::read_file(file, limit);
    (void)std::filesystem::remove_all(folder, error);
    return content;
}

x::suite::Fetch x::suite::curl_fetch(const x::suite::CurlOptions& options)
{
    return [options, config = config_of(options.headers)](const std::string& url, const std::size_t limit) {return fetch_content(options, config, url, limit);};
}

x::suite::Download x::suite::curl_download(const x::suite::CurlOptions& options)
{
    return [options, config = config_of(options.headers)](const std::string& url, const std::filesystem::path& file, const std::uint64_t limit) {
        return curl_to(options, config, url, file, limit);
    };
}
