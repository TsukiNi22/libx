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
##  @file Assets.cpp

File Description:
##  Lookup of the served files and the HTTP answer for one of them
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/web/assets/Assets.hpp"
#include <algorithm>
#include <fstream>
#include <format>

//----------------------------------------------------------------//
/* DEFINE */
static constexpr std::string_view LIBRARY = "/x"; // prefix of the pack of libx
static constexpr std::size_t MAX_PATH_SIZE = 512;
static constexpr std::uintmax_t MAX_FILE_SIZE = 32 * 1024 * 1024; // of a folder

// No "..", no hidden file, no "tests" folder, nothing a file system would read another way
static bool safe_path(std::string_view path)
{
    if (path.empty() || path.size() > MAX_PATH_SIZE || path.front() != '/') return false;
    if (std::ranges::any_of(path, [](const char c) {return c == '\\' || c == ':' || static_cast<unsigned char>(c) < 0x20;})) return false;

    std::string_view rest = path.substr(1);
    while (true) {
        const std::size_t slash = rest.find('/');
        const std::string_view part = rest.substr(0, slash);

        if (part.empty() || part.front() == '.' || part == "tests" || part == "node_modules") return false;
        // The last part
        if (slash == std::string_view::npos) return true;
        rest.remove_prefix(slash + 1);
    }
}

static std::optional<x::web::Asset> from_pack(const x::web::Pack& pack, std::string_view path)
{
    const auto it = std::ranges::lower_bound(pack.entries, path, {}, &x::web::PackEntry::path);

    if (it == pack.entries.end() || it->path != path) return std::nullopt;
    return x::web::Asset{it->mime, std::string(it->etag), std::string(reinterpret_cast<const char*>(it->data), it->size), true};
}

static std::optional<x::web::Asset> from_folder(const std::filesystem::path& folder, std::string_view path)
{
    std::error_code error;
    const std::filesystem::path file = std::filesystem::canonical(folder / std::filesystem::path(path.substr(1)), error);

    if (error || !std::filesystem::is_regular_file(file, error)) return std::nullopt;
    // A symbolic link must not lead out of the folder
    const std::filesystem::path relative = file.lexically_relative(folder);
    if (relative.empty() || *relative.begin() == "..") return std::nullopt;

    const std::uintmax_t size = std::filesystem::file_size(file, error);
    if (error || size > MAX_FILE_SIZE) return std::nullopt;

    std::ifstream stream(file, std::ios::binary);
    std::string body(static_cast<std::size_t>(size), '\0');
    if (!stream || !stream.read(body.data(), static_cast<std::streamsize>(size))) return std::nullopt;
    return x::web::Asset{x::net::content_type(path), "", std::move(body), false};
}

// "*", or one tag of the list (W/ or not)
static bool matches(std::string_view list, std::string_view etag)
{
    if (list == "*") return true;
    return list.find(std::format("\"{}\"", etag)) != std::string_view::npos;
}

void x::web::Assets::add(const x::web::Pack& pack, std::string prefix)
{
    if (!prefix.empty() && (!safe_path(prefix) || prefix.back() == '/'))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Assets: a prefix is \"\" or \"/name\", not: " + prefix);
    this->_packs.emplace_back(std::move(prefix), pack);
}

void x::web::Assets::addLibrary(void) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    this->add(x::web::library_pack(), std::string(LIBRARY));
}

void x::web::Assets::setFolder(const std::filesystem::path& folder)
{
    std::error_code error;
    const std::filesystem::path resolved = std::filesystem::canonical(folder, error);

    if (error || !std::filesystem::is_regular_file(resolved / "index.html", error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Assets: no index.html in: " + folder.string());
    this->_folder = resolved;
}

std::optional<x::web::Asset> x::web::Assets::find(std::string_view path) const
{
    path = path.substr(0, path.find_first_of("?#"));
    if (path == "/") path = "/index.html";
    if (!safe_path(path)) return std::nullopt;

    if (this->_folder) {
        const std::optional<x::web::Asset> found = from_folder(*this->_folder, path);
        if (found) return found;
    }
    for (const auto &[prefix, pack]: this->_packs) {
        // The folder stands for the packs of the application, not for the one of libx
        if (this->_folder && prefix != LIBRARY) continue;
        if (!path.starts_with(prefix) || path.size() <= prefix.size() || path[prefix.size()] != '/') continue;
        const std::optional<x::web::Asset> found = from_pack(pack, path.substr(prefix.size()));
        if (found) return found;
    }
    return std::nullopt;
}

std::vector<std::string> x::web::Assets::paths(void) const
{
    std::vector<std::string> served;

    for (const auto &[prefix, pack]: this->_packs) {
        if (this->_folder && prefix != LIBRARY) continue;
        for (const x::web::PackEntry& entry: pack.entries)
            served.push_back(prefix + std::string(entry.path));
    }
    if (this->_folder) {
        std::error_code error;
        for (const std::filesystem::directory_entry& entry: std::filesystem::recursive_directory_iterator(*this->_folder, error)) {
            const std::string path = "/" + entry.path().lexically_relative(*this->_folder).generic_string();
            if (entry.is_regular_file(error) && safe_path(path)) served.push_back(path);
        }
    }
    std::ranges::sort(served);
    const std::ranges::subrange<std::vector<std::string>::iterator> repeated = std::ranges::unique(served);
    served.erase(repeated.begin(), repeated.end());
    return served;
}

x::net::Response x::web::Assets::answer(std::string_view method, std::string_view path, std::string_view if_none_match) const
{
    x::net::Response response;

    // The server adds its own headers (its Content-Security-Policy among them), and drops the body of a HEAD
    if (!this->_policy.empty()) response.headers.emplace_back("Content-Security-Policy", this->_policy);
    if (method != "GET" && method != "HEAD") {
        response.status = 405;
        response.headers.emplace_back("Allow", "GET, HEAD");
        return response;
    }

    std::optional<x::web::Asset> asset = this->find(path);
    if (!asset) return x::net::Response::error(404);

    const bool no_store = this->_noStore.load();
    response.headers.emplace_back("Cache-Control", no_store ? "no-store" : "no-cache");
    if (!asset->etag.empty() && !no_store) {
        response.headers.emplace_back("ETag", std::format("\"{}\"", asset->etag));
        if (matches(if_none_match, asset->etag)) {
            response.status = 304;
            response.type.clear();
            return response;
        }
    }
    response.type = asset->mime;
    if (asset->gzip) response.headers.emplace_back("Content-Encoding", "gzip");
    response.body = std::move(asset->body);
    return response;
}
