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
##  @file client.hpp

File Description:
##  HTTP client: one request, http or https with the certificate checked
\**************************************************************/

#ifndef X_NET_CLIENT_H
    #define X_NET_CLIENT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>             // _nodiscard
    #include <x/security/crypto/bytes.hpp> // x::security::Bytes
    #include <string_view>                 // std::string_view
    #include <functional>                  // std::function
    #include <filesystem>                  // std::filesystem::path
    #include <cstddef>                     // std::size_t
    #include <utility>                     // std::pair
    #include <chrono>                      // std::chrono::milliseconds
    #include <string>                      // std::string
    #include <vector>                      // std::vector
    #include <map>                         // std::map

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct ClientRequest {
    std::string method = "GET";
    std::string url; // http:// or https://, no user nor password in it
    std::vector<std::pair<std::string, std::string>> headers; // <name, value>, a line break in one is refused
    std::string body;
    std::chrono::milliseconds timeout{30000}; // of the whole exchange
    std::size_t limit = 8 * 1024 * 1024; // bytes of the answer body, more is an error
    std::filesystem::path authority; // https: PEM file of the authorities trusted instead of those of the system
    x::security::Bytes pin; // https: fingerprint of the certificate, trusted whoever signed it, empty: none
    /*
     * Set: the body is handed over as it arrives and not kept (`limit` not used), false ends the exchange;
     * `timeout` then bounds the wait for each piece
    */
    std::function<bool(std::string_view)> chunk;
    /*
     * Asked about ten times a second while waiting: true ends the exchange (Socket). Not while connecting, which
     * `timeout` bounds
    */
    std::function<bool(void)> cancelled;
};

struct ClientResponse {
    int status = 0;
    std::map<std::string, std::string, std::less<>> headers; // <name in lower case, value>
    std::string body;

    _nodiscard std::string_view header(std::string_view name) const; // "" = absent, name in lower case
};

// One event of a text/event-stream
struct ServerEvent {
    std::string event; // "message" when the server gave none
    std::string data; // the "data:" lines, joined by line breaks
    std::string id; // the last one given, "" before
};

//----------------------------------------------------------------//
/* CLASS */

// Events of a stream received piece by piece (ClientRequest::chunk)
class EventReader {
    private:
        std::string _pending; // of a line not ended
        x::net::ServerEvent _event; // being built
        std::size_t _limit;

    public:
        // ---------- Pre-Function -------- //
        // The events this piece completed. Throws Parser: a line or an event over the limit
        _nodiscard std::vector<x::net::ServerEvent> feed(std::string_view piece);

        // ---------- Constructor --------- //
        explicit EventReader(const std::size_t limit = 1024 * 1024): _limit{limit} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * One request on a connection of its own, blocking: never on the thread of a Loop. Redirections are not
 * followed (status and "location" are given), nothing is sent to a proxy. https checks the certificate and the
 * name of the host, TLS 1.2 or newer. Throws InvalidArgument (url, header), SocketInit (no connection),
 * Encryption (certificate refused), Socket (cut, timed out), Parser (answer not HTTP, or over the limit)
*/
_nodiscard x::net::ClientResponse fetch(const x::net::ClientRequest& request);

} // namespace end

#endif /* X_NET_CLIENT_H */
