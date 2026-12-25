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
##  @file web.cpp

File Description:
##  Cookie shared by the web interfaces, and the yes which extends it
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/xid/web.hpp"
#include <algorithm>
#include <chrono>

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard static std::string cookie(std::string_view value, const std::chrono::seconds age, const bool secure)
{
    return std::string(X_XID_WEB_COOKIE "=") + std::string(value) + "; Max-Age=" + std::to_string(age.count())
        + "; Path=/; HttpOnly; SameSite=Strict" + (secure ? "; Secure" : "");
}

_nodiscard std::string x::xid::web_set_cookie(std::string_view token, const bool secure)
{
    constexpr std::string_view allowed = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.";

    if (token.empty() || token.find_first_not_of(allowed) != std::string_view::npos) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Not a token of a browser");
    }
    return ::cookie(token, std::chrono::days{X_XID_WEB_DAYS}, secure);
}

_nodiscard std::string x::xid::web_clear_cookie(const bool secure)
{
    return ::cookie("", std::chrono::seconds{0}, secure);
}

_nodiscard bool x::xid::web_join(x::xid::Store& store, std::string_view token, const x::xid::Scopes& scopes,
    const std::function<bool(const x::xid::Device& browser)>& ask)
{
    const std::optional<x::xid::Device> browser = store.web(token);
    const bool of_xid = std::ranges::any_of(scopes, [](const std::string& scope) {return !x::xid::valid_scope(scope) || scope.starts_with("xid:");});

    if (!browser || scopes.empty() || of_xid) return false;
    if (std::ranges::includes(browser->scopes, scopes)) return true;
    // Dropped by the application: only its own grantWeb() brings it back, never an offer
    if (std::ranges::any_of(scopes, [&store, &browser](const std::string& scope) {
        return store.droppedWeb(browser->id, scope.substr(0, scope.find(':')));
    })) return false;
    if (!ask || !ask(*browser)) return false;
    return store.extendWeb(token, scopes); // false: revoked while the user was asked
}
