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
##  @file Access.hpp

File Description:
##  Door of a local web interface: allowed hosts and origins, one use ticket, session cookie
\**************************************************************/

#ifndef X_NET_ACCESS_H
    #define X_NET_ACCESS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _cold, _nodiscard
    #include "Request.hpp"      // x::net::Request
    #include <string_view>      // std::string_view
    #include <functional>       // std::function
    #include <optional>         // std::optional
    #include <cstdint>          // std::uint16_t
    #include <chrono>           // std::chrono::steady_clock, std::chrono::seconds
    #include <string>           // std::string
    #include <vector>           // std::vector
    #include <mutex>            // std::mutex

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// Tokens are 256 random bits in hexadecimal. No socket here. Thread safe
class Access {
    private:
        std::string _cookie; // name of the session cookie
        std::vector<std::string> _hosts; // exact Host values allowed, lower case
        std::vector<std::string> _origins; // exact Origin values allowed, lower case
        std::string _ticket; // empty = none issued
        std::chrono::steady_clock::time_point _ticketExpiry;
        std::vector<std::string> _sessions; // cookie values (the last 16)
        bool _revoked = false; // no session and no ticket any more
        std::chrono::seconds _ttl; // of a ticket
        std::function<std::chrono::steady_clock::time_point(void)> _now;
        mutable std::mutex _lock;

        // ---------- Pre-Function -------- //
        _nodiscard std::string newSession_(void); // with the lock held

    public:
        // ---------- Pre-Function -------- //
        /* configuration */
        _cold void bind(const std::uint16_t port, std::string_view scheme = "http"); // allow 127.0.0.1:<port> and localhost:<port>
        _cold void allow(std::string_view host, std::string_view origin);

        /* ticket and session */
        _cold _nodiscard std::string issueTicket(void); // a new ticket replaces the previous one
        _cold _nodiscard std::optional<std::string> redeem(std::string_view ticket); // cookie value: the ticket dies on the first try, right or wrong
        /*
         * Cookie value of a new session for a client the application authenticated itself (a pairing code...):
         * whoever calls this vouches for it. The pending ticket is left as it is. "" once revoked
        */
        _cold _nodiscard std::string openSession(void);
        _hot _nodiscard bool hasSession(std::string_view cookieHeader) const;
        _cold void revoke(void) noexcept; // every session and the ticket, for good

        /* checks */
        _hot _nodiscard bool hostAllowed(std::string_view host) const;
        _hot _nodiscard bool originAllowed(std::string_view origin) const;
        _hot _nodiscard bool allows(const x::net::Request& request) const; // host, origin when sent (required to change anything), session

        // ------------ Function ---------- //
        _nodiscard std::string setCookie(std::string_view session, const bool secure = false) const {return this->_cookie + "=" + std::string(session) + "; HttpOnly; SameSite=Strict; Path=/" + (secure ? "; Secure" : "");}; // Set-Cookie value: HttpOnly, SameSite=Strict

        // ---------- Constructor --------- //
        explicit Access(std::string cookie, const std::chrono::seconds ticketTtl = std::chrono::seconds(30), std::function<std::chrono::steady_clock::time_point(void)> now = std::chrono::steady_clock::now);
};

} // namespace end

#endif /* X_NET_ACCESS_H */
