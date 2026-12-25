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
##  @file client.cpp

File Description:
##  HTTP client: the request, the answer as it arrives, events of a stream
\**************************************************************/

#define _Exception
#define _Attribute
#define _Platform
#include <utils/utils.hpp>
#include "x/security/crypto/hash.hpp"
#include "x/security/tls/Session.hpp"
#include "x/net/socket/IpAddress.hpp"
#include "x/security/tls/policy.hpp"
#include "x/net/platform/system.hpp"
#include "x/net/socket/Socket.hpp"
#include "x/net/http/client.hpp"
#include "x/net/http/parser.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <charconv>
#include <optional>
#include <climits>
#include <cctype>

//----------------------------------------------------------------//
/* DEFINE */
#define X_CLIENT_HEAD_LIMIT std::size_t{65536} // bytes of the head of an answer
#define X_CLIENT_AGENT "libx"
#define X_CLIENT_STEP 100 // ms between two looks at ClientRequest::cancelled

// Where a request goes
struct Url {
    std::string host; // an IPv6 address without its brackets
    std::string target; // path and query
    std::uint16_t port = 0;
    bool tls = false;
};

// How the body of an answer ends
enum class Framing {
    Length,
    Chunked,
    Close, // with the connection
};

// The answer as it arrives
struct Answer {
    const x::net::ClientRequest& request;
    x::net::ClientResponse response;
    x::net::detail::ChunkedDecoder chunks;
    std::string buffer; // received, not taken yet
    std::uint64_t left = 0; // of a Content-Length
    Framing framing = Framing::Close;
    bool head = false; // read
    bool done = false;
};

// Never with a url in it: a query may hold a secret
[[noreturn]] static void refuse(const utils::exception::InternalCode code, const std::string& info)
{
    throw utils::exception::ErrorException(code, info);
}

_nodiscard static bool is_token(std::string_view text)
{
    return !text.empty() && std::ranges::all_of(text, [](const unsigned char c) {
        return std::isalnum(c) != 0 || std::string_view("!#$%&'*+-.^_`|~").find(static_cast<char>(c)) != std::string_view::npos;
    });
}

_nodiscard static std::uint16_t parse_port(std::string_view text)
{
    std::uint16_t port = 0;
    const auto [last, error] = std::from_chars(text.data(), text.data() + text.size(), port);

    if (error != std::errc() || last != text.data() + text.size() || port == 0)
        refuse(utils::exception::InternalCode::InvalidArgument, "Url with a bad port");
    return port;
}

// "host", "host:port", "[address]" or "[address]:port"
static void parse_authority(std::string_view authority, Url& url)
{
    std::string_view port;

    if (authority.find('@') != std::string_view::npos)
        refuse(utils::exception::InternalCode::InvalidArgument, "Url with a user or a password: give them in a header");
    if (authority.starts_with('[')) {
        const std::size_t close = authority.find(']');

        if (close == std::string_view::npos) refuse(utils::exception::InternalCode::InvalidArgument, "Url with an address not closed");
        url.host = authority.substr(1, close - 1);
        if (url.host.find(':') == std::string::npos || url.host.find('%') != std::string::npos || !x::net::IpAddress::parse(url.host))
            refuse(utils::exception::InternalCode::InvalidArgument, "Url with a bad IPv6 address");
        port = authority.substr(close + 1);
    } else {
        const std::size_t colon = authority.find(':');

        url.host = authority.substr(0, colon);
        if (url.host.empty() || !std::ranges::all_of(url.host, [](const unsigned char c) {return std::isalnum(c) != 0 || c == '.' || c == '-' || c == '_';}))
            refuse(utils::exception::InternalCode::InvalidArgument, "Url with a bad host");
        if (colon != std::string_view::npos) port = authority.substr(colon);
    }
    url.port = url.tls ? 443 : 80;
    if (port.empty()) return;
    if (port.front() != ':') refuse(utils::exception::InternalCode::InvalidArgument, "Url with a bad host");
    url.port = parse_port(port.substr(1));
}

_nodiscard static Url parse_url(std::string_view text)
{
    Url url;

    // A space or a line break would end the request line early
    if (std::ranges::any_of(text, [](const unsigned char c) {return c <= ' ' || c >= 0x7F;}))
        refuse(utils::exception::InternalCode::InvalidArgument, "Url with a space, a control or a non ASCII character");

    const std::size_t separator = text.find("://");
    const std::string scheme = separator == std::string_view::npos ? std::string() : x::app::lower(text.substr(0, separator));

    if (scheme != "http" && scheme != "https") refuse(utils::exception::InternalCode::InvalidArgument, "Url neither http nor https");
    url.tls = scheme == "https";
    text.remove_prefix(separator + 3);
    text = text.substr(0, text.find('#'));

    const std::size_t end = text.find_first_of("/?");

    parse_authority(text.substr(0, end), url);
    url.target = end == std::string_view::npos ? "/" : std::string(text.substr(end));
    if (url.target.front() == '?') url.target.insert(0, "/");
    return url;
}

_nodiscard static bool given(const x::net::ClientRequest& request, std::string_view name)
{
    return std::ranges::any_of(request.headers, [name](const std::pair<std::string, std::string>& header) {
        return x::app::lower(header.first) == name;
    });
}

// The bytes of the request, nothing in it able to add a header or a second request
_nodiscard static std::string compose(const x::net::ClientRequest& request, const Url& url)
{
    if (!is_token(request.method)) refuse(utils::exception::InternalCode::InvalidArgument, "Bad method");
    for (const auto& [name, value]: request.headers) {
        const std::string lower = x::app::lower(name);

        if (!is_token(name) || value.find_first_of(std::string_view("\r\n\0", 3)) != std::string::npos)
            refuse(utils::exception::InternalCode::InvalidArgument, "Header with a line break or a bad name");
        if (lower == "content-length" || lower == "transfer-encoding" || lower == "connection")
            refuse(utils::exception::InternalCode::InvalidArgument, "Header set by fetch itself: " + lower);
    }

    const std::string host = url.host.find(':') == std::string::npos ? url.host : "[" + url.host + "]";
    std::string out = request.method + " " + url.target + " HTTP/1.1\r\n";

    if (!given(request, "host")) out += "Host: " + host + (url.port == (url.tls ? 443 : 80) ? "" : ":" + std::to_string(url.port)) + "\r\n";
    if (!given(request, "user-agent")) out += "User-Agent: " X_CLIENT_AGENT "\r\n";
    for (const auto& [name, value]: request.headers) out += name + ": " + value + "\r\n";
    if (!request.body.empty() || request.method == "POST" || request.method == "PUT" || request.method == "PATCH")
        out += "Content-Length: " + std::to_string(request.body.size()) + "\r\n";
    out += "Connection: close\r\n\r\n";
    out += request.body;
    return out;
}

// Status line and headers, `text` ending with the line break of the last one
static void read_head(std::string_view text, x::net::ClientResponse& response)
{
    std::size_t end = text.find("\r\n");
    const std::string_view line = text.substr(0, end);

    if (line.size() < 12 || !line.starts_with("HTTP/1.") || line[8] != ' ' || (line.size() > 12 && line[12] != ' '))
        refuse(utils::exception::InternalCode::Parser, "The answer is not HTTP");

    const auto [last, error] = std::from_chars(line.data() + 9, line.data() + 12, response.status);

    if (error != std::errc() || last != line.data() + 12 || response.status < 100 || response.status > 599)
        refuse(utils::exception::InternalCode::Parser, "Bad status of the answer");
    response.headers.clear();
    for (std::size_t start = end + 2; start < text.size(); start = end + 2) {
        end = text.find("\r\n", start);

        const std::string_view field = text.substr(start, end - start);
        const std::size_t colon = field.find(':');

        if (colon == std::string_view::npos || !is_token(field.substr(0, colon))
            || field.find_first_of(std::string_view("\r\n\0", 3)) != std::string_view::npos)
            refuse(utils::exception::InternalCode::Parser, "Bad header in the answer");

        const std::string name = x::app::lower(field.substr(0, colon));
        const std::string_view value = x::app::trim(field.substr(colon + 1));
        const auto [entry, added] = response.headers.emplace(name, value);

        if (added) continue;
        if (name != "content-length") entry->second.append(", ").append(value);
        else if (entry->second != value) refuse(utils::exception::InternalCode::Parser, "Two lengths in the answer");
    }
}

// From the status and the headers, where the body ends
static void frame(Answer& answer)
{
    const int status = answer.response.status;
    const std::string_view encoding = answer.response.header("transfer-encoding");
    const bool length = answer.response.headers.contains("content-length");

    answer.head = true;
    if (answer.request.method == "HEAD" || status == 101 || status == 204 || status == 304) {
        answer.done = true;
        return;
    }
    if (!encoding.empty()) {
        if (length || x::app::lower(encoding) != "chunked")
            refuse(utils::exception::InternalCode::Parser, "Transfer encoding of the answer not understood");
        answer.framing = Framing::Chunked;
        return;
    }
    if (!length) return;

    const x::net::Parse result = x::net::detail::parse_length(answer.response.header("content-length"), answer.left);

    if (result == x::net::Parse::Invalid) refuse(utils::exception::InternalCode::Parser, "Bad length of the answer");
    if (result != x::net::Parse::Complete || (!answer.request.chunk && answer.left > answer.request.limit))
        refuse(utils::exception::InternalCode::Parser, "Body of the answer over the limit");
    answer.framing = Framing::Length;
    answer.done = answer.left == 0;
}

// false: the caller has enough
_nodiscard static bool deliver(Answer& answer, std::string_view piece)
{
    if (piece.empty()) return true;
    if (answer.request.chunk) return answer.request.chunk(piece);
    if (piece.size() > answer.request.limit - answer.response.body.size())
        refuse(utils::exception::InternalCode::Parser, "Body of the answer over the limit");
    answer.response.body.append(piece);
    return true;
}

// false: more bytes are needed for the head
_nodiscard static bool take_head(Answer& answer)
{
    const std::string_view start = std::string_view(answer.buffer).substr(0, 5);
    const std::size_t end = answer.buffer.find("\r\n\r\n");

    if (!std::string_view("HTTP/").starts_with(start)) refuse(utils::exception::InternalCode::Parser, "The answer is not HTTP");
    if ((end == std::string::npos ? answer.buffer.size() : end + 4) > X_CLIENT_HEAD_LIMIT)
        refuse(utils::exception::InternalCode::Parser, "Head of the answer too large");
    if (end == std::string::npos) return false;
    read_head(std::string_view(answer.buffer).substr(0, end + 2), answer.response);
    answer.buffer.erase(0, end + 4);
    // 100 Continue and the like are not the answer
    if (answer.response.status >= 200 || answer.response.status == 101) frame(answer);
    return true;
}

static void take_body(Answer& answer)
{
    if (answer.framing == Framing::Chunked) {
        const x::net::detail::Chunk result = answer.chunks.feed(answer.buffer, [&answer](std::string_view piece) {return deliver(answer, piece);});

        if (result == x::net::detail::Chunk::Invalid) refuse(utils::exception::InternalCode::Parser, "Bad chunk in the answer");
        answer.done = result != x::net::detail::Chunk::More;
        return;
    }

    std::string_view piece = answer.buffer;

    if (answer.framing == Framing::Length) {
        piece = piece.substr(0, static_cast<std::size_t>(std::min<std::uint64_t>(answer.left, piece.size())));
        answer.left -= piece.size();
        answer.done = answer.left == 0;
    }
    if (!deliver(answer, piece)) answer.done = true;
    answer.buffer.clear();
}

static void take(Answer& answer, std::string_view data)
{
    answer.buffer.append(data);
    while (!answer.head) {
        if (!take_head(answer)) return;
    }
    if (!answer.done) take_body(answer);
}

_nodiscard x::net::ClientResponse x::net::fetch(const x::net::ClientRequest& request)
{
    const Url url = parse_url(request.url);
    std::string plain = compose(request, url); // not encrypted yet
    std::optional<x::security::Context> context;

    if (url.tls) {
        context.emplace(x::security::Context::web(request.pin.empty() ? request.authority : std::filesystem::path()));
        if (!request.pin.empty()) x::security::detail::ignore_authorities(*context);
    }

    std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + request.timeout;
    x::net::Socket socket = x::net::Socket::connect(url.host, url.port, request.timeout);
    std::optional<x::security::Session> tls;
    std::string wire; // to write on the network
    Answer answer{request, {}, {}, {}, 0, Framing::Close, false, false};
    bool writing = true;
    bool sent = !url.tls; // the request is in `wire`, or given to the session
    bool closed = false;

    if (url.tls) {
        tls.emplace(*context, url.host);
        wire = tls->take();
    } else {
        wire = std::move(plain);
    }
    while (!answer.done && !closed) {
        if (writing && !wire.empty()) {
            std::size_t written = 0;

            // A server may answer before it has read everything: what it says is still read
            writing = socket.write(wire, written) != x::net::Io::Gone;
            wire.erase(0, written);
        }

        const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());
        pollfd entry = {};

        if (left.count() <= 0) refuse(utils::exception::InternalCode::Socket, "No answer in time");
        if (request.cancelled && request.cancelled()) refuse(utils::exception::InternalCode::Socket, "Request cancelled");
        entry.fd = socket.fd();
        entry.events = static_cast<short>(writing && !wire.empty() ? POLLIN | POLLOUT : POLLIN);
        if (utils::platform::poll(&entry, 1, static_cast<int>(std::min<long long>(left.count(), request.cancelled ? X_CLIENT_STEP : INT_MAX))) <= 0) continue;
        if ((entry.revents & (POLLIN | POLLHUP | POLLERR)) == 0) continue;

        std::string received;
        const x::net::Io result = socket.read(received);

        if (result == x::net::Io::Later) continue;
        if (result == x::net::Io::Gone) break;
        if (!tls) {
            take(answer, received);
        } else {
            std::string clear;
            const bool open = tls->feed(received, clear);

            // Nothing of the request leaves before the certificate is checked
            if (!sent && tls->established()) {
                if (!request.pin.empty() && !x::security::constant_equal(tls->peerFingerprint(), request.pin))
                    refuse(utils::exception::InternalCode::Encryption, "The certificate of the host is not the pinned one");
                (void)tls->send(plain);
                plain.clear();
                sent = true;
            }
            wire += tls->take();
            if (!clear.empty()) take(answer, clear);
            if (!open) {
                if (!tls->error().empty() && !answer.done)
                    refuse(tls->established() ? utils::exception::InternalCode::Socket : utils::exception::InternalCode::Encryption, "TLS: " + tls->error());
                closed = true; // by a close_notify
            }
        }
        // Following a stream: the time is that of the wait for each piece
        if (request.chunk) deadline = std::chrono::steady_clock::now() + request.timeout;
    }

    // Without a length the body ends with the connection, which TLS has to announce: cut otherwise
    const bool ended = answer.head && answer.framing == Framing::Close && (!url.tls || closed);

    if (!answer.done && !ended) refuse(utils::exception::InternalCode::Socket, "Connection cut before the end of the answer");
    return std::move(answer.response);
}

_nodiscard std::string_view x::net::ClientResponse::header(std::string_view name) const
{
    const std::map<std::string, std::string, std::less<>>::const_iterator found = this->headers.find(name);

    return found == this->headers.end() ? std::string_view() : std::string_view(found->second);
}

// One line of a text/event-stream into the event being built, an empty one ends it
static void take_line(std::string_view line, x::net::ServerEvent& event, const std::size_t limit, std::vector<x::net::ServerEvent>& events)
{
    if (line.starts_with("\xEF\xBB\xBF")) line.remove_prefix(3);
    if (line.empty()) {
        if (!event.data.empty()) {
            events.push_back({event.event.empty() ? "message" : event.event, event.data, event.id});
            events.back().data.pop_back(); // the line break after the last line
        }
        event.event.clear();
        event.data.clear();
        return;
    }

    const std::size_t colon = line.find(':');

    if (colon == 0) return; // comment

    const std::string_view field = line.substr(0, colon);
    std::string_view value = colon == std::string_view::npos ? std::string_view() : line.substr(colon + 1);

    if (value.starts_with(' ')) value.remove_prefix(1);
    if (field == "data") {
        if (event.data.size() + value.size() > limit) refuse(utils::exception::InternalCode::Parser, "Event over the limit");
        event.data.append(value).push_back('\n');
    } else if (field == "event") {
        event.event = value;
    } else if (field == "id" && value.find('\0') == std::string_view::npos) {
        event.id = value;
    }
}

_nodiscard std::vector<x::net::ServerEvent> x::net::EventReader::feed(std::string_view piece)
{
    std::vector<x::net::ServerEvent> events;

    // A '\r' kept alone: its line is taken already, a '\n' right after belongs to it
    if (this->_pending == "\r" && !piece.empty()) {
        this->_pending.clear();
        if (piece.front() == '\n') piece.remove_prefix(1);
    }
    while (!piece.empty()) {
        const std::size_t end = piece.find_first_of("\r\n");
        const std::size_t size = std::min(end, piece.size());

        if (this->_pending.size() + size > this->_limit) refuse(utils::exception::InternalCode::Parser, "Line of an event over the limit");
        this->_pending.append(piece.substr(0, size));
        if (end == std::string_view::npos) break;

        const bool carriage = piece[end] == '\r';

        piece.remove_prefix(end + 1);
        take_line(this->_pending, this->_event, this->_limit, events);
        this->_pending.clear();
        if (!carriage) continue;
        if (piece.empty()) this->_pending = "\r";
        else if (piece.front() == '\n') piece.remove_prefix(1);
    }
    return events;
}
