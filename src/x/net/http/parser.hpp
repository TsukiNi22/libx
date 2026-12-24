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
##  @file parser.hpp

File Description:
##  Pieces of HTTP/1.1 read as they arrive: head of a request, chunked body
\**************************************************************/

#ifndef X_NET_HTTP_PARSER_H
    #define X_NET_HTTP_PARSER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>         // _hot, _nodiscard
    #include "x/net/http/Request.hpp"  // x::net::Request, RequestLimits, Parse
    #include <string_view>             // std::string_view
    #include <functional>              // std::function
    #include <cstdint>                 // std::uint64_t
    #include <cstddef>                 // std::size_t
    #include <string>                  // std::string

namespace x::net::detail { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Chunk {
    More,    // more bytes needed
    Done,    // the last chunk and its trailer taken
    Invalid, // not a chunked body
    Refused, // by the sink
};

//----------------------------------------------------------------//
/* CLASS */

// A chunked body taken as it arrives: the line of a size and the trailer are bounded
class ChunkedDecoder {
    private:
        enum class Part {Size, Data, Break, Trailer, End};

        Part _part = Part::Size;
        std::uint64_t _left = 0; // bytes of the chunk not taken yet
        std::size_t _trailer = 0; // bytes of the trailer read

    public:
        // ---------- Pre-Function -------- //
        // Takes what it can from the front of `buffer`, handing the data to `sink` (false: Refused)
        _hot _nodiscard x::net::detail::Chunk feed(std::string& buffer, const std::function<bool(std::string_view)>& sink);
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Request line and headers, without the body: `size` their bytes with the empty line, `old` HTTP/1.0
_hot _nodiscard x::net::Parse parse_head(std::string_view buffer, x::net::Request& request, const x::net::RequestLimits& limits, std::size_t& size, bool& old);
// Of a Content-Length: Complete, Invalid, or BodyLimit for more than 64 bits hold
_nodiscard x::net::Parse parse_length(std::string_view text, std::uint64_t& length);

} // namespace end

#endif /* X_NET_HTTP_PARSER_H */
