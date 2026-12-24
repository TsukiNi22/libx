/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file Request.cpp

File Description:
##  HTTP/1.1 request and its bounded parser
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/net/http/Request.hpp"
#include "x/net/http/parser.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <charconv>

_nodiscard static std::string_view trimmed(std::string_view text)
{
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t')) text.remove_prefix(1);
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t')) text.remove_suffix(1);
    return text;
}

_nodiscard static int hex_value(const char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

_nodiscard std::optional<std::string> x::net::percent_decode(std::string_view text)
{
    std::string result;

    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        char c = text[i];

        if (c == '%') {
            if (i + 2 >= text.size()) return std::nullopt;

            const int high = hex_value(text[i + 1]);
            const int low = hex_value(text[i + 2]);

            if (high < 0 || low < 0) return std::nullopt;
            c = static_cast<char>((high << 4) | low);
            i += 2;
        }
        if (c == '\0') return std::nullopt;
        result += c;
    }
    return result;
}

_nodiscard std::string_view x::net::cookie_value(std::string_view header, std::string_view name)
{
    while (!header.empty()) {
        const std::size_t end = header.find(';');
        const std::string_view pair = trimmed(header.substr(0, end));
        const std::size_t equal = pair.find('=');

        if (equal != std::string_view::npos && pair.substr(0, equal) == name) return pair.substr(equal + 1);
        if (end == std::string_view::npos) break;
        header.remove_prefix(end + 1);
    }
    return {};
}

_nodiscard std::string_view x::net::Request::header(std::string_view name) const
{
    const auto it = this->headers.find(name);

    return it == this->headers.end() ? std::string_view() : std::string_view(it->second);
}

_nodiscard std::optional<std::string> x::net::Request::parameter(std::string_view name) const
{
    std::string_view rest = this->query;

    while (!rest.empty()) {
        const std::size_t end = rest.find('&');
        const std::string_view pair = rest.substr(0, end);
        const std::size_t equal = pair.find('=');

        if (pair.substr(0, equal) == name) {
            std::string value(equal == std::string_view::npos ? std::string_view() : pair.substr(equal + 1));

            std::replace(value.begin(), value.end(), '+', ' ');
            return x::net::percent_decode(value);
        }
        if (end == std::string_view::npos) break;
        rest.remove_prefix(end + 1);
    }
    return std::nullopt;
}

// "GET /path?query HTTP/1.1"
_nodiscard static bool request_line(std::string_view line, x::net::Request& request, bool& old)
{
    const std::size_t first = line.find(' ');
    const std::size_t last = line.rfind(' ');

    if (first == std::string_view::npos || last == first) return false;

    const std::string_view method = line.substr(0, first);
    const std::string_view target = line.substr(first + 1, last - first - 1);
    const std::string_view version = line.substr(last + 1);

    if (method.empty() || method.size() > 16 || !std::all_of(method.begin(), method.end(), [](const char c) {return c >= 'A' && c <= 'Z';})) return false;
    if (version != "HTTP/1.1" && version != "HTTP/1.0") return false;
    if (target.empty() || target.front() != '/' || target.find(' ') != std::string_view::npos) return false;

    const std::size_t mark = target.find('?');
    const std::optional<std::string> path = x::net::percent_decode(target.substr(0, mark));

    // Decoded first: an escaped ".." is one too
    if (!path || path->find("..") != std::string::npos || path->find('\\') != std::string::npos) return false;
    request.method = method;
    request.path = *path;
    request.query = mark == std::string_view::npos ? std::string_view() : target.substr(mark + 1);
    old = version == "HTTP/1.0";
    return true;
}

_nodiscard static bool header_line(std::string_view line, x::net::Request& request)
{
    const std::size_t colon = line.find(':');

    if (colon == 0 || colon == std::string_view::npos) return false;

    const std::string_view name = line.substr(0, colon);
    const std::string_view value = trimmed(line.substr(colon + 1));

    if (name.find_first_of(" \t") != std::string_view::npos) return false;
    if (value.find('\r') != std::string_view::npos || value.find('\n') != std::string_view::npos || value.find('\0') != std::string_view::npos) return false;

    const std::string key = x::app::lower(name);
    const auto it = request.headers.find(key);

    if (it == request.headers.end()) {
        request.headers.emplace(key, value);
        return true;
    }

    // Two lengths or two hosts: nobody knows which one counts
    if (key == "content-length" || key == "host") return false;
    it->second += key == "cookie" ? "; " : ", ";
    it->second += value;
    return true;
}

_hot _nodiscard x::net::Parse x::net::detail::parse_head(std::string_view buffer, x::net::Request& request, const x::net::RequestLimits& limits,
    std::size_t& size, bool& old)
{
    const std::size_t end = buffer.find("\r\n\r\n");

    if (end == std::string_view::npos) return buffer.size() > limits.header ? x::net::Parse::HeaderLimit : x::net::Parse::Incomplete;
    if (end + 4 > limits.header) return x::net::Parse::HeaderLimit;

    std::string_view head = buffer.substr(0, end + 2);
    x::net::Request parsed;
    bool first = true;

    old = false;
    while (!head.empty()) {
        const std::size_t stop = head.find("\r\n");
        const std::string_view line = head.substr(0, stop);

        if (first && !request_line(line, parsed, old)) return x::net::Parse::Invalid;
        if (!first && !header_line(line, parsed)) return x::net::Parse::Invalid;
        first = false;
        head.remove_prefix(stop + 2);
    }

    // HTTP/1.0 closes unless it asked otherwise
    if (old && x::app::lower(parsed.header("connection")) != "keep-alive") parsed.headers["connection"] = "close";
    parsed.peer = request.peer;
    request = std::move(parsed);
    size = end + 4;
    return x::net::Parse::Complete;
}

_nodiscard x::net::Parse x::net::detail::parse_length(std::string_view text, std::uint64_t& length)
{
    const auto [stop, error] = std::from_chars(text.data(), text.data() + text.size(), length);

    if (error == std::errc::result_out_of_range) return x::net::Parse::BodyLimit;
    if (error != std::errc() || stop != text.data() + text.size() || text.empty()) return x::net::Parse::Invalid;
    return x::net::Parse::Complete;
}

_hot _nodiscard x::net::Parse x::net::parse_request(std::string& buffer, x::net::Request& request, const x::net::RequestLimits& limits)
{
    x::net::Request parsed;
    std::size_t size = 0;
    std::uint64_t length = 0;
    bool old = false;

    parsed.peer = request.peer;

    const x::net::Parse head = x::net::detail::parse_head(buffer, parsed, limits, size, old);

    if (head != x::net::Parse::Complete) return head;
    if (parsed.headers.contains("transfer-encoding")) return x::net::Parse::Unsupported;
    if (parsed.headers.contains("content-length")) {
        const x::net::Parse announced = x::net::detail::parse_length(parsed.header("content-length"), length);

        if (announced != x::net::Parse::Complete) return announced;
    }
    if (length > limits.body) return x::net::Parse::BodyLimit;
    if (buffer.size() - size < length) return x::net::Parse::Incomplete;

    parsed.body = buffer.substr(size, static_cast<std::size_t>(length));
    buffer.erase(0, size + static_cast<std::size_t>(length));
    request = std::move(parsed);
    return x::net::Parse::Complete;
}
