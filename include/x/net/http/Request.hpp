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
##  @file Request.hpp

File Description:
##  HTTP/1.1 request and its bounded parser
\**************************************************************/

#ifndef X_NET_REQUEST_H
    #define X_NET_REQUEST_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _hot, _nodiscard
    #include "../socket/IpAddress.hpp"  // x::net::IpAddress
    #include <string_view>              // std::string_view
    #include <optional>                 // std::optional
    #include <cstddef>                  // std::size_t
    #include <string>                   // std::string
    #include <map>                      // std::map

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Parse {
    Incomplete,  // more bytes needed
    Complete,    // request taken from the buffer
    Invalid,     // 400
    HeaderLimit, // 431
    BodyLimit,   // 413
    Unsupported, // 501: chunked body
};

//----------------------------------------------------------------//
/* STRUCT */
struct RequestLimits {
    std::size_t header = 16384; // bytes of the request line and headers
    std::size_t body = 1024 * 1024;
};

struct Request {
    std::string method; // upper case
    std::string path; // percent decoded, starts with '/', no ".." and no '\\'
    std::string query; // raw
    std::map<std::string, std::string, std::less<>> headers; // <name in lower case, value>
    std::string body;
    x::net::IpAddress peer;

    _nodiscard std::string_view header(std::string_view name) const; // "" = absent, name in lower case
    _nodiscard std::optional<std::string> parameter(std::string_view name) const; // of the query, decoded
    _nodiscard std::string_view cookie(std::string_view name) const; // "" = absent
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_hot _nodiscard x::net::Parse parse_request(std::string& buffer, x::net::Request& request, const x::net::RequestLimits& limits = {});
_nodiscard std::optional<std::string> percent_decode(std::string_view text); // nullopt: broken escape or NUL
_nodiscard std::string_view cookie_value(std::string_view header, std::string_view name); // of a Cookie header

//----------------------------------------------------------------//
/* FUNCTION */
inline std::string_view x::net::Request::cookie(std::string_view name) const {return x::net::cookie_value(this->header("cookie"), name);};

} // namespace end

#endif /* X_NET_REQUEST_H */
