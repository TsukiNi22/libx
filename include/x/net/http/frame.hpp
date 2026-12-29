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
##  @file frame.hpp

File Description:
##  RFC 6455 frames and handshake key, without socket
\**************************************************************/

#ifndef X_NET_FRAME_H
    #define X_NET_FRAME_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _hot, _nodiscard
    #include <x/security/crypto/bytes.hpp>  // x::security::to_base64
    #include <x/security/crypto/hash.hpp>   // x::security::sha1
    #include <string_view>                  // std::string_view
    #include <optional>                     // std::optional
    #include <cstdint>                      // std::uint8_t
    #include <cstddef>                      // std::size_t
    #include <string>                       // std::string
    #include <array>                        // std::array

    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_WEBSOCKET_GUID "258EAFA5-E914-47DA-95CA-C5AB0DC85B11" // RFC 6455

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Opcode: std::uint8_t {
    Continuation = 0x0,
    Text = 0x1,
    Binary = 0x2,
    Close = 0x8,
    Ping = 0x9,
    Pong = 0xA,
};

//----------------------------------------------------------------//
/* STRUCT */
struct FrameLimits {
    std::size_t message = 32 * 1024 * 1024; // biggest message accepted
    std::size_t text = 64 * 1024; // biggest text (control) message accepted
};

struct Message {
    x::net::Opcode opcode = x::net::Opcode::Text; // Text, Binary, Close, Ping or Pong
    std::string payload;
};

struct Violation {
    int code = 1002; // close code to send
    std::string reason;
};

//----------------------------------------------------------------//
/* CLASS */

// Bytes received -> whole messages (fragments assembled). Clients must mask, servers must not (5.1)
class FrameReader {
    private:
        std::string _buffer;
        std::string _fragments; // payload of a fragmented message
        std::optional<x::net::Opcode> _fragmented; // its opcode
        std::optional<x::net::Violation> _violation;
        x::net::FrameLimits _limits;
        bool _masked = true; // frames received are masked (server side)

    public:
        // ---------- Pre-Function -------- //
        _hot _nodiscard std::optional<x::net::Message> next(void); // nullopt: more bytes needed, or violation

        // ------------ Function ---------- //
        _hot inline void append(std::string_view data) {if (!this->_violation) this->_buffer.append(data);}; // nothing kept after a violation

        /* limits: of the frames not read yet */
        inline void limit(const x::net::FrameLimits& limits) {this->_limits = limits;};

        /* getter */
        _nodiscard inline const std::optional<x::net::Violation>& violation(void) const {return this->_violation;};
        _nodiscard inline const x::net::FrameLimits& limits(void) const                 {return this->_limits;};

        // ---------- Constructor --------- //
        explicit FrameReader(const bool masked, const x::net::FrameLimits& limits = {}): _limits{limits}, _masked{masked} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_hot _nodiscard std::string encode_frame(const x::net::Opcode opcode, std::string_view payload, const std::optional<std::array<char, 4>>& mask = std::nullopt); // one final frame
_nodiscard std::string close_payload(const int code, std::string_view reason); // reason cut to 120 bytes
_nodiscard inline std::string websocket_accept(std::string_view key) {return x::security::to_base64(x::security::sha1(std::string(key) + X_WEBSOCKET_GUID));}; // Sec-WebSocket-Accept

} // namespace end

#endif /* X_NET_FRAME_H */
