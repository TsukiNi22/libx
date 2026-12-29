/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file common.cpp

File Description:
##  Folder lock, names of secrets, bounded JSON
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/xid/Identity.hpp"
#include "x/xid/lists.hpp"
#include "common.hpp"
#include <algorithm>
#include <thread>
#include <chrono>

//----------------------------------------------------------------//
/* DEFINE */
#define X_XID_LOCK_TRIES 500 // of 20 ms
#define X_XID_JSON_DEPTH 16  // no message and no file of xid is nested deeper than 4
#define X_XID_SLICE std::chrono::milliseconds{100} // how soon a wait sees that it must stop

x::xid::detail::FolderLock::FolderLock(const std::filesystem::path& home)
: _lock{home / "lock"}
{
    for (int tries = 0; !this->_lock.tryLock(); ++tries) {
        if (tries >= X_XID_LOCK_TRIES) _unlikely {
            throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "The folder of xid stays held by another process");
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
}

_nodiscard std::string x::xid::detail::secret_name(const std::filesystem::path& home, std::string_view name)
{
    std::string entry(name);

    if (home.lexically_normal() == x::xid::default_home().lexically_normal()) return entry;
    entry += '-';
    entry += x::security::to_hex(x::security::sha256(home.lexically_normal().generic_string())).substr(0, 16);
    return entry;
}

// Counted before the parser sees it: a deep document must not reach its recursion
_nodiscard static bool shallow(std::string_view text)
{
    bool quoted = false;
    int depth = 0;

    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];

        if (quoted) {
            if (c == '\\') ++i;
            else if (c == '"') quoted = false;
        } else if (c == '"') {
            quoted = true;
        } else if (c == '{' || c == '[') {
            if (++depth > X_XID_JSON_DEPTH) return false;
        } else if (c == '}' || c == ']') {
            --depth;
        }
    }
    return true;
}

_nodiscard std::optional<x::app::Value> x::xid::detail::parse_object(std::string_view text, const std::size_t limit)
{
    if (text.size() > limit || !shallow(text)) return std::nullopt;

    x::app::Value value = x::app::Value::parse(text, nullptr, false);

    if (value.is_discarded() || !value.is_object()) return std::nullopt;
    return value;
}

_nodiscard std::string x::xid::detail::canonical_text(const x::app::Value& value)
{
    if (!value.is_structured()) return value.dump(-1, ' ', true, x::app::Value::error_handler_t::replace);

    std::string text(value.is_object() ? "{" : "[");
    bool first = true;

    for (const auto& [key, item]: value.items()) {
        if (!first) text += ", ";
        first = false;
        if (value.is_object()) {
            text += x::app::Value(key).dump(-1, ' ', true, x::app::Value::error_handler_t::replace);
            text += ": ";
        }
        text += x::xid::detail::canonical_text(item);
    }
    text += value.is_object() ? '}' : ']';
    return text;
}

_nodiscard std::optional<std::string> x::xid::detail::frame_of(const x::app::Value& value)
{
    const std::string body = value.dump(-1, ' ', false, x::app::Value::error_handler_t::replace);
    std::string frame;

    if (body.size() > X_XID_FRAME_MAX) return std::nullopt;
    for (int shift = 24; shift >= 0; shift -= 8) frame += static_cast<char>((body.size() >> shift) & 0xFF);
    frame += body;
    return frame;
}

_nodiscard bool x::xid::detail::send_frame(x::net::TlsStream& stream, const x::app::Value& value, const std::chrono::milliseconds timeout)
{
    const std::optional<std::string> frame = x::xid::detail::frame_of(value);

    return frame && stream.send(*frame, timeout);
}

_nodiscard std::optional<x::app::Value> x::xid::detail::receive_frame(x::net::TlsStream& stream, std::string& buffer,
    const std::chrono::steady_clock::time_point deadline, const std::size_t limit, const std::function<bool(void)>& stop, bool* broken)
{
    while (true) {
        if (buffer.size() >= 4) {
            std::size_t size = 0;

            for (std::size_t i = 0; i < 4; ++i) size = (size << 8) | static_cast<unsigned char>(buffer[i]);
            if (size > limit) {
                if (broken) *broken = true;
                return std::nullopt;
            }
            if (buffer.size() - 4 >= size) {
                std::optional<x::app::Value> value = x::xid::detail::parse_object(std::string_view(buffer).substr(4, size), limit);

                buffer.erase(0, size + 4);
                if (!value && broken) *broken = true;
                return value;
            }
        }

        const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now());

        if (left.count() <= 0 || (stop && stop())) return std::nullopt;
        if (!stream.receive(buffer, std::min(left, X_XID_SLICE))) {
            if (broken) *broken = true;
            return std::nullopt;
        }
    }
}
