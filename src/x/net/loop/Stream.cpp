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
##  @file Stream.cpp

File Description:
##  TCP connection of a loop, over TLS when asked
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/net/loop/Stream.hpp"
#include <chrono>

//----------------------------------------------------------------//
/* DEFINE */
#define X_STREAM_READS 16 // of 64 KiB per turn: the other connections get theirs
#define X_STREAM_LINGER std::chrono::seconds(2)

void x::net::Stream::finish_(const std::string& error)
{
    if (this->_closed) return;

    const std::shared_ptr<x::net::Stream> self = this->shared_from_this(); // the loop may hold the last reference
    const std::function<void(const std::string&)> callback = std::move(this->_onClose);

    this->_closed = true;
    this->_loop.unwatch(this->_socket.fd());
    this->_socket.close();
    this->_out.clear();
    this->_sent = 0;
    this->_pending = 0;

    // The callbacks own their objects: dropped to break the cycles. A running one was moved out
    this->_onOpen = nullptr;
    this->_onData = nullptr;
    this->_onClose = nullptr;
    this->_source = nullptr;
    if (callback) callback(error);
}

void x::net::Stream::flush_(void)
{
    if (this->_closed) return;
    if (this->_sent == this->_out.size() && this->_source) this->pull_();
    if (this->_closed) return;

    std::size_t written = 0;
    const x::net::Io result = this->_socket.write(std::string_view(this->_out).substr(this->_sent), written);

    this->_sent += written;
    if (result == x::net::Io::Gone) {
        this->finish_("Connection lost");
        return;
    }
    if (this->_sent == this->_out.size()) {
        this->_out.clear();
        this->_sent = 0;
    } else if (this->_sent >= this->_out.size() / 2) {
        this->_out.erase(0, this->_sent);
        this->_sent = 0;
    }
    this->_pending = this->_out.size() - this->_sent;
    this->_loop.wantWrite(this->_socket.fd(), !this->_out.empty() || this->_source);
    if (this->_closing && this->_out.empty()) this->finish_("");
}

void x::net::Stream::pull_(void)
{
    std::string piece;
    // Moved out while running: finish_ may drop it from inside
    std::function<bool(std::string&)> source = std::move(this->_source);

    this->_source = nullptr;

    const bool more = source(piece);

    if (this->_closed) return;
    if (this->_tls) {
        (void)this->_tls->send(piece);
        this->_out.append(this->_tls->take());
    } else {
        this->_out.append(piece);
    }
    if (more) this->_source = std::move(source);
    else if (this->_closeAfter) this->shut_();
}

void x::net::Stream::pull(std::function<bool(std::string&)> source)
{
    if (this->_closed || this->_closing) return;
    this->_source = std::move(source);
    this->_loop.wantWrite(this->_socket.fd(), true);
}

void x::net::Stream::shut_(void)
{
    if (this->_tls) {
        this->_tls->close();
        this->_out.append(this->_tls->take());
    }
    this->_closing = true;

    const std::weak_ptr<x::net::Stream> weak = this->weak_from_this();

    (void)this->_loop.after(X_STREAM_LINGER, [weak] {
        if (const std::shared_ptr<x::net::Stream> self = weak.lock()) self->finish_("");
    });
}

void x::net::Stream::queue_(std::string_view data)
{
    if (this->_closed || data.empty()) return;
    this->_out.append(data);
    if (this->_out.size() - this->_sent > this->_limit) {
        this->finish_("Peer too slow");
        return;
    }
    this->flush_();
}

void x::net::Stream::receive_(void)
{
    std::string network;
    std::string plain;

    for (int i = 0; i < X_STREAM_READS && !this->_closed; ++i) {
        network.clear();

        const x::net::Io result = this->_socket.read(network);

        if (result == x::net::Io::Later) return;
        if (result == x::net::Io::Gone) {
            this->finish_("");
            return;
        }

        bool alive = true;

        plain.clear();
        if (this->_tls) {
            alive = this->_tls->feed(network, plain);
            this->queue_(this->_tls->take()); // handshake and alerts
            if (!this->_opened && this->_tls->established() && !this->_closed) {
                const std::function<void(void)> callback = std::move(this->_onOpen);

                this->_opened = true;
                if (callback) callback();
            }
        } else {
            plain = network;
        }
        if (!plain.empty() && !this->_closed && this->_onData) {
            // Moved out while running: the callback may replace it (websocket upgrade)
            std::function<void(std::string_view)> callback = std::move(this->_onData);

            this->_onData = nullptr;
            callback(plain);
            if (!this->_onData && !this->_closed) this->_onData = std::move(callback);
        }
        if (!alive) {
            this->finish_(this->_tls->error());
            return;
        }
    }
}

void x::net::Stream::handle_(const x::net::Ready& ready)
{
    if (ready.readable || ready.failed) this->receive_();
    if (ready.writable && !this->_closed) this->flush_();
    if (ready.failed && !ready.readable && !this->_closed) this->finish_("Connection lost");
}

void x::net::Stream::start(void)
{
    const std::shared_ptr<x::net::Stream> self = this->shared_from_this();

    // Held by the watch: once dropped (closed, or the loop destroyed) the callbacks break their cycles
    const std::shared_ptr<x::net::Stream> held(self.get(), [self](x::net::Stream* stream) {
        stream->_onOpen = nullptr;
        stream->_onData = nullptr;
        stream->_onClose = nullptr;
    });

    this->_loop.watch(this->_socket.fd(), [held](const x::net::Ready& ready) {
        const std::shared_ptr<x::net::Stream> alive = held->shared_from_this();

        alive->handle_(ready);
    });
    if (this->_tls) {
        this->queue_(this->_tls->take()); // ClientHello
        return;
    }
    this->_opened = true;

    const std::function<void(void)> callback = std::move(this->_onOpen);

    if (callback) callback();
}

void x::net::Stream::send(std::string data)
{
    if (!this->_loop.inside()) {
        this->_loop.post([self = this->shared_from_this(), bytes = std::move(data)] {
            if (self->_closed || self->_closing) return;
            if (self->_tls) {
                (void)self->_tls->send(bytes);
                self->queue_(self->_tls->take());
            } else {
                self->queue_(bytes);
            }
        });
        return;
    }
    if (this->_closed || this->_closing) return;
    if (this->_tls) {
        (void)this->_tls->send(data);
        this->queue_(this->_tls->take());
        return;
    }
    this->queue_(data);
}

void x::net::Stream::close(void)
{
    if (!this->_loop.inside()) {
        this->_loop.post([self = this->shared_from_this()] {self->close();});
        return;
    }
    if (this->_closed || this->_closing) return;
    if (this->_source) {
        this->_closeAfter = true; // the source first
        return;
    }
    this->shut_();
    this->flush_();
}

void x::net::Stream::abort(void)
{
    if (!this->_loop.inside()) {
        this->_loop.post([self = this->shared_from_this()] {self->finish_("");});
        return;
    }
    this->finish_("");
}

x::net::Stream::Stream(x::net::Loop& loop, x::net::Socket socket, std::optional<x::security::Session> tls, const x::net::Peer& peer)
: _loop{loop}, _socket{std::move(socket)}, _tls{std::move(tls)}, _peer{peer}
{
    /* Nothing */
}
