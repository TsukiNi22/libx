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
##  @file web.hpp

File Description:
##  One browser for the web interfaces of every application
\**************************************************************/

#ifndef X_XID_WEB_H
    #define X_XID_WEB_H
    //----------------------------------------------------------------//
    /* DEFINE */

    /* shared by every application of a computer */
    #define X_XID_WEB_COOKIE "xid-web" // cookie of a browser
    #define X_XID_WEB_DAYS 30          // after the last code typed or yes given

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                    // _nodiscard
    #include "../security/crypto/random.hpp"      // x::security::random_id
    #include "Store.hpp"                          // x::xid::Store, Device
    #include "lists.hpp"                          // x::xid::Scopes
    #include <string_view>                        // std::string_view
    #include <functional>                         // std::function
    #include <string>                             // std::string

namespace x::xid { // namespace start

/*
 * One browser, every web interface of a computer. Each application:
 *  - lets a new browser in by its own code: new_web_token(), Store::grantWeb(), sends web_set_cookie()
 *  - at every request: Store::allowsWeb(request.cookie(X_XID_WEB_COOKIE), "<app>:<right>"), so a browser revoked in
 *    one application is refused at once by all
 *  - meets a browser it does not let in but Store::web() knows: web_join(), one yes of the user on the computer,
 *    never by itself, then sends web_set_cookie() again
 * A cookie ignores the port: every server of this host name receives it, and SameSite does not separate the ports.
 * Check the Origin header (x::net::Access::originAllowed) of what changes something. A cookie set under TLS
 * (Secure) is not sent to an application served without it
*/

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard inline std::string new_web_token(void) {return x::security::random_id(32);}; // 256 bits, hexadecimal; throws Encryption
// Value of a Set-Cookie header: HttpOnly, SameSite=Strict, Secure when `secure` (served under TLS)
// throws InvalidArgument: a token which would add to the header
_nodiscard std::string web_set_cookie(std::string_view token, const bool secure);
_nodiscard std::string web_clear_cookie(const bool secure);
// A known browser asks for more: `ask` is the yes of the user of the computer (blocking: not on a network loop).
// false: unknown or revoked browser, an application which dropped it (never asked), a right of "xid", or refused.
// throws Read, Write
_nodiscard bool web_join(x::xid::Store& store, std::string_view token, const x::xid::Scopes& scopes,
    const std::function<bool(const x::xid::Device& browser)>& ask);

} // namespace end

#endif /* X_XID_WEB_H */
