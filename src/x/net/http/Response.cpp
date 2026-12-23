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
##  @file Response.cpp

File Description:
##  HTTP answer and the security headers of every one
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/net/http/Response.hpp"
#include <system_error>
#define _Attribute
#include <functional>
#include <algorithm>
#include <cctype>
#include <array>

_nodiscard static bool same_name(std::string_view a, std::string_view b)
{
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const unsigned char left, const unsigned char right) {return std::tolower(left) == std::tolower(right);});
}

_nodiscard x::net::Response x::net::Response::text(const int status, std::string body)
{
    return {status, "text/plain; charset=utf-8", std::move(body), {}};
}

_nodiscard x::net::Response x::net::Response::json(const x::app::Value& value, const int status)
{
    return {status, "application/json; charset=utf-8", value.dump(-1, ' ', false, x::app::Value::error_handler_t::replace), {}};
}

_nodiscard x::net::Response x::net::Response::fromFile(const std::filesystem::path& file, std::string type, const std::uint64_t offset, const std::uint64_t limit)
{
    std::error_code error;
    const bool regular = std::filesystem::is_regular_file(file, error);
    const std::uintmax_t size = regular ? std::filesystem::file_size(file, error) : 0;

    if (!regular || error) return x::net::Response::error(404);
    if (offset > size) return x::net::Response::error(400);

    x::net::Response response;

    response.type = std::move(type);
    response.file = file;
    response.offset = offset;
    response.length = std::min<std::uint64_t>(size - offset, limit);
    return response;
}

_nodiscard std::string_view x::net::status_text(const int status)
{
    switch (status) {
        case 101: return "Switching Protocols";
        case 200: return "OK";
        case 202: return "Accepted";
        case 204: return "No Content";
        case 301: return "Moved Permanently";
        case 302: return "Found";
        case 303: return "See Other";
        case 304: return "Not Modified";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 408: return "Request Timeout";
        case 409: return "Conflict";
        case 413: return "Content Too Large";
        case 429: return "Too Many Requests";
        case 431: return "Request Header Fields Too Large";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        case 503: return "Service Unavailable";
        default: return "Unknown";
    }
}

_nodiscard std::string_view x::net::content_type(std::string_view path)
{
    // Same table as web/pack/embed.py
    static constexpr std::array<std::pair<std::string_view, std::string_view>, 22> TYPES = {{
        {".html", "text/html; charset=utf-8"},
        {".htm", "text/html; charset=utf-8"},
        {".css", "text/css; charset=utf-8"},
        {".js", "text/javascript; charset=utf-8"},
        {".mjs", "text/javascript; charset=utf-8"},
        {".json", "application/json; charset=utf-8"},
        {".map", "application/json; charset=utf-8"},
        {".webmanifest", "application/manifest+json; charset=utf-8"},
        {".txt", "text/plain; charset=utf-8"},
        {".md", "text/markdown; charset=utf-8"},
        {".svg", "image/svg+xml"},
        {".png", "image/png"},
        {".jpg", "image/jpeg"},
        {".jpeg", "image/jpeg"},
        {".gif", "image/gif"},
        {".webp", "image/webp"},
        {".ico", "image/x-icon"},
        {".woff", "font/woff"},
        {".woff2", "font/woff2"},
        {".ttf", "font/ttf"},
        {".wasm", "application/wasm"},
        {".apk", "application/vnd.android.package-archive"},
    }};
    const std::size_t dot = path.find_last_of("./");
    std::string extension;

    if (dot != std::string_view::npos && path[dot] == '.') {
        for (const char c: path.substr(dot))
            extension += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    for (const auto &[suffix, type]: TYPES)
        if (extension == suffix) return type;
    return "application/octet-stream";
}

_nodiscard std::string x::net::serialize(const x::net::Response& response, const x::net::SecurityHeaders& security, const bool head, const bool close)
{
    const std::array<std::pair<std::string_view, std::string_view>, 7> defaults = {{
        {"Content-Security-Policy", security.csp},
        {"X-Content-Type-Options", "nosniff"},
        {"Referrer-Policy", "no-referrer"},
        {"Cache-Control", "no-store"},
        {"Cross-Origin-Opener-Policy", "same-origin"},
        {"Cross-Origin-Resource-Policy", "same-origin"},
        {"Permissions-Policy", security.permissions},
    }};
    const std::function<bool(std::string_view)> unsafe = [](std::string_view text) {return text.find_first_of("\r\n") != std::string_view::npos;};
    std::string result = "HTTP/1.1 " + std::to_string(response.status) + " " + std::string(x::net::status_text(response.status)) + "\r\n";

    if (!unsafe(response.type) && !response.type.empty()) result += "Content-Type: " + response.type + "\r\n";
    const std::uint64_t length = response.file.empty() ? response.body.size() : response.length;

    // A status without content has no length of its own
    if (response.status != 204 && response.status != 304) result += "Content-Length: " + std::to_string(length) + "\r\n";
    result += close ? "Connection: close\r\n" : "Connection: keep-alive\r\n";
    for (const auto &[name, value]: defaults) {
        const bool replaced = std::any_of(response.headers.begin(), response.headers.end(), [&](const std::pair<std::string, std::string>& own) {return same_name(own.first, name);});

        if (!replaced && !value.empty()) result += std::string(name) + ": " + std::string(value) + "\r\n";
    }
    for (const auto &[name, value]: response.headers) {
        if (name.empty() || unsafe(name) || unsafe(value)) continue;
        result += name + ": " + value + "\r\n";
    }
    result += "\r\n";
    if (!head && response.file.empty()) result += response.body; // a file is sent by the server, after this
    return result;
}
