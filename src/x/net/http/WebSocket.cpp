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
##  @file WebSocket.cpp

File Description:
##  WebSocket of a server or of a client, over a stream of a loop
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include "x/net/http/WebSocket.hpp"
#include <functional>
#include <algorithm>
#include <utility>

//----------------------------------------------------------------//
/* DEFINE */
#define X_CLOSE_TIMEOUT std::chrono::milliseconds(1500) // the peer never answered the close

// Clients mask their frames (RFC 6455, 5.3)
_nodiscard static std::string frame_of(const x::net::Opcode opcode, std::string_view payload, const bool server)
{
    if (server) return x::net::encode_frame(opcode, payload);

    const x::security::Bytes random = x::security::random_bytes(4);
    std::array<char, 4> mask{};

    std::copy_n(random.begin(), mask.size(), mask.begin());
    return x::net::encode_frame(opcode, payload, mask);
}

void x::net::WebSocket::closed_(void)
{
    const std::function<void(void)> callback = std::move(this->_onClose);

    this->_open = false;
    this->_onText = nullptr;
    this->_onBinary = nullptr;
    this->_onClose = nullptr;
    if (this->_leave) std::exchange(this->_leave, nullptr)();
    if (callback) callback();
}

void x::net::WebSocket::frame_(const x::net::Opcode opcode, std::string_view payload)
{
    if (opcode == x::net::Opcode::Close) {
        if (this->_open.exchange(false)) this->_stream->send(frame_of(x::net::Opcode::Close, payload.substr(0, 2), this->_server));
        this->_stream->close();
        return;
    }
    if (!this->_open) return;
    if (opcode == x::net::Opcode::Ping) {
        // Before admit(), a peer which does not read gets no pile of answers
        if (this->_leave && this->_stream->pending() > this->_reader.limits().message) this->_stream->abort();
        else this->_stream->send(frame_of(x::net::Opcode::Pong, payload, this->_server));
        return;
    }
    if (opcode != x::net::Opcode::Text && opcode != x::net::Opcode::Binary) return;

    std::function<void(std::string_view)>& slot = opcode == x::net::Opcode::Text ? this->_onText : this->_onBinary;

    if (!slot) return;

    // Moved out while running: the callback may close the socket, which drops them
    std::function<void(std::string_view)> callback = std::move(slot);

    slot = nullptr;
    callback(payload);
    if (!slot && this->_open) slot = std::move(callback);
}

void x::net::WebSocket::receive_(std::string_view data)
{
    const std::shared_ptr<x::net::WebSocket> self = this->shared_from_this();

    this->_heard = true;
    this->_reader.append(data);
    while (const std::optional<x::net::Message> message = this->_reader.next()) this->frame_(message->opcode, message->payload);
    if (this->_reader.violation()) this->close(this->_reader.violation()->code, this->_reader.violation()->reason);
}

void x::net::WebSocket::arm_(void)
{
    (void)this->_stream->loop().after(this->_every, [weak = this->weak_from_this(), beat = this->_beat] {
        if (const std::shared_ptr<x::net::WebSocket> self = weak.lock()) self->beat_(beat);
    });
}

void x::net::WebSocket::beat_(const std::uint64_t beat) // xstyle: ignore CPP-SINGLE-STATEMENT (frame_of is private to this file)
{
    if (beat != this->_beat || !this->_open) return;
    if (!this->_heard && this->_stream->pending() >= this->_left) {
        this->abort();
        return;
    }
    this->_heard = false;
    this->_stream->send(frame_of(x::net::Opcode::Ping, {}, this->_server));
    this->_left = this->_stream->pending();
    this->arm_();
}

_nodiscard std::shared_ptr<x::net::WebSocket> x::net::WebSocket::attach(std::shared_ptr<x::net::Stream> stream, const bool server, const x::net::FrameLimits& limits)
{
    const std::shared_ptr<x::net::WebSocket> socket = std::make_shared<x::net::WebSocket>(stream, server, limits);

    stream->onData([socket](std::string_view data) {socket->receive_(data);});
    stream->onClose([socket](const std::string&) {socket->closed_();});
    return socket;
}

void x::net::WebSocket::sendText(std::string_view text) // xstyle: ignore CPP-SINGLE-STATEMENT (frame_of is private to this file)
{
    if (this->_open) this->_stream->send(frame_of(x::net::Opcode::Text, text, this->_server));
}

_hot void x::net::WebSocket::sendBinary(std::string_view data) // xstyle: ignore CPP-SINGLE-STATEMENT (frame_of is private to this file)
{
    if (this->_open) this->_stream->send(frame_of(x::net::Opcode::Binary, data, this->_server));
}

void x::net::WebSocket::close(const int code, std::string_view reason)
{
    if (!this->_open.exchange(false)) return;
    this->_stream->send(frame_of(x::net::Opcode::Close, x::net::close_payload(code, reason), this->_server));

    const std::weak_ptr<x::net::Stream> weak = this->_stream;
    x::net::Loop& loop = this->_stream->loop();
    const std::function<void(void)> expire = [&loop, weak] {
        (void)loop.after(X_CLOSE_TIMEOUT, [weak] {
            if (const std::shared_ptr<x::net::Stream> stream = weak.lock()) stream->abort();
        });
    };

    if (loop.inside()) expire();
    else loop.post(expire);
}

void x::net::WebSocket::abort(void)
{
    this->_open = false;
    this->_stream->abort();
}

void x::net::WebSocket::hold_(const x::net::FrameLimits& until, std::function<void(void)> leave)
{
    this->_admitted = this->_reader.limits();
    this->_reader.limit({std::min(until.message, this->_admitted.message), std::min(until.text, this->_admitted.text)});
    this->_leave = std::move(leave);
}

void x::net::WebSocket::admit(void)
{
    x::net::Loop& loop = this->_stream->loop();

    if (!loop.inside()) {
        loop.post([self = this->shared_from_this()] {self->admit();});
        return;
    }
    if (!this->_leave) return;
    this->_reader.limit(this->_admitted);
    std::exchange(this->_leave, nullptr)();
}

void x::net::WebSocket::keepAlive(const std::chrono::milliseconds every)
{
    x::net::Loop& loop = this->_stream->loop();

    if (!loop.inside()) {
        loop.post([self = this->shared_from_this(), every] {self->keepAlive(every);});
        return;
    }
    ++this->_beat;
    this->_every = every;
    this->_heard = true;
    if (every > std::chrono::milliseconds::zero() && this->_open) this->arm_();
}

x::net::WebSocket::WebSocket(std::shared_ptr<x::net::Stream> stream, const bool server, const x::net::FrameLimits& limits)
: _stream{std::move(stream)}, _reader{server, limits}, _server{server}
{
    /* Nothing */
}
