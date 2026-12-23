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
##  @file Response.hpp

File Description:
##  HTTP answer and the security headers of every one
\**************************************************************/

#ifndef X_NET_RESPONSE_H
    #define X_NET_RESPONSE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include <x/app/settings/access.hpp>    // x::app::Value
    #include <string_view>                  // std::string_view
    #include <filesystem>                   // std::filesystem::path
    #include <cstdint>                      // std::uint64_t
    #include <utility>                      // std::pair
    #include <limits>                       // std::numeric_limits
    #include <string>                       // std::string
    #include <vector>                       // std::vector

    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_HTTP_CSP "default-src 'self'; img-src 'self' blob: data:; connect-src 'self'; style-src 'self' 'unsafe-inline'; script-src 'self'; worker-src 'self' blob:; frame-ancestors 'none'; object-src 'none'; base-uri 'none'; form-action 'none'"

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Response {
    int status = 200;
    std::string type = "text/plain; charset=utf-8";
    std::string body;
    std::vector<std::pair<std::string, std::string>> headers; // added ones, a line break in one drops it
    std::filesystem::path file; // empty = none; else the body is read from it in pieces, `body` is not sent
    std::uint64_t offset = 0;   // of the file
    std::uint64_t length = 0;   // bytes of the file sent

    // ---------- Pre-Function -------- //
    _nodiscard static x::net::Response text(const int status, std::string body);
    _nodiscard static x::net::Response json(const x::app::Value& value, const int status = 200);
    _nodiscard static x::net::Response error(const int status); // text of the status
    /*
     * A file sent in pieces as the peer reads it, never loaded whole: from `offset`, `limit` bytes at most.
     * 404 when it cannot be read, 400 when the offset is past its end. The server answers with the size it had
     * here and drops the connection when the file got shorter meanwhile
    */
    _nodiscard static x::net::Response fromFile(const std::filesystem::path& file, std::string type, const std::uint64_t offset = 0,
        const std::uint64_t limit = std::numeric_limits<std::uint64_t>::max());
};

struct SecurityHeaders {
    std::string csp = X_HTTP_CSP;
    std::string permissions = "camera=(self), microphone=(), geolocation=()"; // camera: QR scanner of the web clients
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string serialize(const x::net::Response& response, const x::net::SecurityHeaders& security, const bool head, const bool close);
_nodiscard std::string_view status_text(const int status);
_nodiscard std::string_view content_type(std::string_view path); // by the extension, any case

/* FUNCTION */
inline x::net::Response x::net::Response::error(const int status) {return x::net::Response::text(status, std::string(x::net::status_text(status)) + "\n");};

} // namespace end

#endif /* X_NET_RESPONSE_H */
