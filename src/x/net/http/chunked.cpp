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
##  @file chunked.cpp

File Description:
##  Chunked body of HTTP/1.1, decoded as it arrives
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/net/http/parser.hpp"
#include <algorithm>
#include <charconv>

//----------------------------------------------------------------//
/* DEFINE */
#define X_CHUNK_LINE std::size_t{1024} // of a size and its extensions
#define X_CHUNK_TRAILER std::size_t{8192}

// Size of a chunk, its extensions ignored
_nodiscard static bool chunk_size(std::string_view line, std::uint64_t& size)
{
    const char* end = line.data() + line.size();
    const auto [stop, error] = std::from_chars(line.data(), end, size, 16);

    if (error != std::errc() || stop == line.data()) return false;

    std::string_view rest(stop, static_cast<std::size_t>(end - stop));

    if (rest.find_first_of(std::string_view("\r\n\0", 3)) != std::string_view::npos) return false;
    while (!rest.empty() && (rest.front() == ' ' || rest.front() == '\t')) rest.remove_prefix(1);
    return rest.empty() || rest.front() == ';';
}

_hot _nodiscard x::net::detail::Chunk x::net::detail::ChunkedDecoder::feed(std::string& buffer, const std::function<bool(std::string_view)>& sink)
{
    x::net::detail::Chunk result = x::net::detail::Chunk::More;
    std::size_t pos = 0;

    while (result == x::net::detail::Chunk::More && this->_part != Part::End) {
        if (this->_part == Part::Data) {
            const std::size_t size = static_cast<std::size_t>(std::min<std::uint64_t>(this->_left, buffer.size() - pos));

            if (size == 0) break;
            if (!sink(std::string_view(buffer).substr(pos, size))) {
                result = x::net::detail::Chunk::Refused;
                break;
            }
            pos += size;
            this->_left -= size;
            if (this->_left == 0) this->_part = Part::Break;
            continue;
        }
        if (this->_part == Part::Break) {
            if (buffer.size() - pos < 2) break;
            if (buffer.compare(pos, 2, "\r\n") != 0) result = x::net::detail::Chunk::Invalid;
            pos += 2;
            this->_part = Part::Size;
            continue;
        }

        // The other parts are lines
        const std::size_t end = buffer.find("\r\n", pos);
        const std::size_t length = (end == std::string::npos ? buffer.size() : end) - pos;
        const bool trailer = this->_part == Part::Trailer;

        if (trailer ? this->_trailer + length > X_CHUNK_TRAILER : length > X_CHUNK_LINE) {
            result = x::net::detail::Chunk::Invalid;
            break;
        }
        if (end == std::string::npos) break;

        const std::string_view line = std::string_view(buffer).substr(pos, length);

        pos = end + 2;
        if (trailer) {
            this->_trailer += length + 2;
            if (line.empty()) this->_part = Part::End;
        } else if (!chunk_size(line, this->_left)) {
            result = x::net::detail::Chunk::Invalid;
        } else {
            this->_part = this->_left == 0 ? Part::Trailer : Part::Data;
        }
    }
    buffer.erase(0, std::min(pos, buffer.size()));
    if (result == x::net::detail::Chunk::More && this->_part == Part::End) return x::net::detail::Chunk::Done;
    return result;
}
