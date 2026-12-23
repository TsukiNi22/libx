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
##  @file Access.cpp

File Description:
##  Door of a local web interface: allowed hosts and origins, one use ticket, session cookie
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/net/http/Access.hpp"
#include "x/app/text.hpp"
#include <algorithm>

//----------------------------------------------------------------//
/* DEFINE */
#define X_ACCESS_SESSIONS 16 // cookies alive at once

_nodiscard static std::string token(void)
{
    return x::security::to_hex(x::security::random_bytes(32));
}

_cold void x::net::Access::bind(const std::uint16_t port, std::string_view scheme)
{
    for (const std::string_view name: {"127.0.0.1", "localhost"}) {
        const std::string host = std::string(name) + ":" + std::to_string(port);

        this->allow(host, std::string(scheme) + "://" + host);
    }
}

_cold void x::net::Access::allow(std::string_view host, std::string_view origin)
{
    const std::lock_guard lock(this->_lock);

    if (!host.empty()) this->_hosts.push_back(x::app::lower(host));
    if (!origin.empty()) this->_origins.push_back(x::app::lower(origin));
}

_cold _nodiscard std::string x::net::Access::issueTicket(void)
{
    const std::lock_guard lock(this->_lock);

    if (this->_revoked) return "";
    this->_ticket = token();
    this->_ticketExpiry = this->_now() + this->_ttl;
    return this->_ticket;
}

_cold _nodiscard std::optional<std::string> x::net::Access::redeem(std::string_view ticket)
{
    const std::lock_guard lock(this->_lock);

    if (this->_revoked || this->_ticket.empty()) return std::nullopt;

    const std::string expected = std::move(this->_ticket);

    this->_ticket.clear();
    if (this->_now() > this->_ticketExpiry || !x::security::constant_equal(ticket, expected)) return std::nullopt;
    return this->newSession_();
}

_nodiscard std::string x::net::Access::newSession_(void)
{
    this->_sessions.push_back(token());
    if (this->_sessions.size() > X_ACCESS_SESSIONS) this->_sessions.erase(this->_sessions.begin());
    return this->_sessions.back();
}

_cold _nodiscard std::string x::net::Access::openSession(void)
{
    const std::lock_guard lock(this->_lock);

    if (this->_revoked) return "";
    return this->newSession_();
}

_hot _nodiscard bool x::net::Access::hasSession(std::string_view cookieHeader) const
{
    const std::string_view value = x::net::cookie_value(cookieHeader, this->_cookie);
    const std::lock_guard lock(this->_lock);
    bool found = false;

    // Every one compared: the time doesn't tell which
    for (const std::string& session: this->_sessions) found = x::security::constant_equal(value, session) || found;
    return found;
}

_cold void x::net::Access::revoke(void) noexcept
{
    const std::lock_guard lock(this->_lock);

    this->_revoked = true;
    this->_ticket.clear();
    this->_sessions.clear();
}

_hot _nodiscard bool x::net::Access::hostAllowed(std::string_view host) const
{
    const std::string wanted = x::app::lower(host);
    const std::lock_guard lock(this->_lock);

    return std::find(this->_hosts.begin(), this->_hosts.end(), wanted) != this->_hosts.end();
}

_hot _nodiscard bool x::net::Access::originAllowed(std::string_view origin) const
{
    const std::string wanted = x::app::lower(origin);
    const std::lock_guard lock(this->_lock);

    return std::find(this->_origins.begin(), this->_origins.end(), wanted) != this->_origins.end();
}

_hot _nodiscard bool x::net::Access::allows(const x::net::Request& request) const
{
    const std::string_view origin = request.header("origin");

    if (!this->hostAllowed(request.header("host"))) return false;
    if (origin.empty()) {
        if (request.method != "GET" && request.method != "HEAD") return false;
    } else if (!this->originAllowed(origin)) {
        return false;
    }
    return this->hasSession(request.header("cookie"));
}

x::net::Access::Access(std::string cookie, const std::chrono::seconds ticketTtl, std::function<std::chrono::steady_clock::time_point(void)> now)
: _cookie{std::move(cookie)}, _ttl{ticketTtl}, _now{std::move(now)}
{
    /* Nothing */
}
