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
#include "common.hpp"
#include <thread>
#include <chrono>

//----------------------------------------------------------------//
/* DEFINE */
#define X_XID_LOCK_TRIES 500 // of 20 ms
#define X_XID_JSON_DEPTH 16  // no message and no file of xid is nested deeper than 4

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
