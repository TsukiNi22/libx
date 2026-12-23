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
##  @file frame.cpp

File Description:
##  RFC 6455 frames and handshake key, without socket
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/net/http/frame.hpp"
#include <functional>
#include <algorithm>

//----------------------------------------------------------------//
/* DEFINE */
#define X_WEBSOCKET_GUID "258EAFA5-E914-47DA-95CA-C5AB0DC85B11" // RFC 6455
#define X_CLOSE_REASON 120 // bytes

_nodiscard static bool is_control(const std::uint8_t opcode)
{
    return (opcode & 0x8) != 0;
}

_hot _nodiscard std::optional<x::net::Message> x::net::FrameReader::next(void)
{
    const std::function<std::nullopt_t(const int, std::string)> fail = [this](const int code, std::string reason) {
        this->_violation = x::net::Violation{code, std::move(reason)};
        this->_buffer.clear();
        this->_fragments.clear();
        return std::nullopt;
    };

    while (!this->_violation && this->_buffer.size() >= 2) {
        const std::uint8_t first = static_cast<std::uint8_t>(this->_buffer[0]);
        const std::uint8_t second = static_cast<std::uint8_t>(this->_buffer[1]);
        const bool final = (first & 0x80) != 0;
        const std::uint8_t opcode = first & 0x0F;
        const bool masked = (second & 0x80) != 0;
        std::uint64_t length = second & 0x7F;
        std::size_t header = 2;

        if ((first & 0x70) != 0) return fail(1002, "Reserved bits");
        if (masked != this->_masked) return fail(1002, "Bad masking");
        if (opcode > 0x2 && opcode != 0x8 && opcode != 0x9 && opcode != 0xA) return fail(1002, "Unknown opcode");
        if (length >= 126) {
            const std::size_t bytes = length == 126 ? 2 : 8;

            if (this->_buffer.size() < header + bytes) return std::nullopt;
            length = 0;
            for (std::size_t i = 0; i < bytes; ++i) length = (length << 8) | static_cast<std::uint8_t>(this->_buffer[header + i]);
            header += bytes;
        }

        // Checked on the announced length: nothing too big is ever buffered
        const bool text = opcode == 0x1 || (opcode == 0x0 && this->_fragmented == x::net::Opcode::Text);

        if (is_control(opcode) && (length > 125 || !final)) return fail(1002, "Bad control frame");
        if (length > this->_limits.message || (!is_control(opcode) && length > this->_limits.message - this->_fragments.size())) return fail(1009, "Message too big");
        if (text && length + this->_fragments.size() > this->_limits.text) return fail(1009, "Control message too big");

        const std::size_t mask = masked ? 4 : 0;

        if (this->_buffer.size() < header + mask + length) return std::nullopt;

        std::string payload = this->_buffer.substr(header + mask, static_cast<std::size_t>(length));

        if (masked)
            for (std::size_t i = 0; i < payload.size(); ++i) payload[i] ^= this->_buffer[header + i % 4];
        this->_buffer.erase(0, header + mask + static_cast<std::size_t>(length));
        if (is_control(opcode)) return x::net::Message{static_cast<x::net::Opcode>(opcode), std::move(payload)};
        if (opcode == 0x0) {
            if (!this->_fragmented) return fail(1002, "Unexpected continuation");
            this->_fragments += payload;
        } else {
            if (this->_fragmented) return fail(1002, "Unfinished message");
            this->_fragmented = static_cast<x::net::Opcode>(opcode);
            this->_fragments = std::move(payload);
        }
        if (!final) continue;

        x::net::Message message{*this->_fragmented, std::move(this->_fragments)};

        this->_fragmented.reset();
        this->_fragments.clear();
        return message;
    }
    return std::nullopt;
}

_hot _nodiscard std::string x::net::encode_frame(const x::net::Opcode opcode, std::string_view payload, const std::optional<std::array<char, 4>>& mask)
{
    const std::uint64_t length = payload.size();
    const std::uint8_t flag = mask ? 0x80 : 0x00;
    std::string frame;

    frame.reserve(payload.size() + 14);
    frame += static_cast<char>(0x80 | static_cast<std::uint8_t>(opcode));
    if (length < 126) {
        frame += static_cast<char>(flag | length);
    } else {
        const int bytes = length <= 0xFFFF ? 2 : 8;

        frame += static_cast<char>(flag | (bytes == 2 ? 126 : 127));
        for (int i = bytes - 1; i >= 0; --i) frame += static_cast<char>((length >> (8 * i)) & 0xFF);
    }
    if (!mask) {
        frame += payload;
        return frame;
    }
    frame.append(mask->data(), mask->size());
    for (std::size_t i = 0; i < payload.size(); ++i) frame += static_cast<char>(payload[i] ^ (*mask)[i % 4]);
    return frame;
}

_nodiscard std::string x::net::close_payload(const int code, std::string_view reason)
{
    std::string payload;

    payload += static_cast<char>((code >> 8) & 0xFF);
    payload += static_cast<char>(code & 0xFF);
    payload += reason.substr(0, X_CLOSE_REASON);
    return payload;
}

_nodiscard std::string x::net::websocket_accept(std::string_view key) // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return x::security::to_base64(x::security::sha1(std::string(key) + X_WEBSOCKET_GUID));
}
