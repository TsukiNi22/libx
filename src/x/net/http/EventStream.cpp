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
##  @file EventStream.cpp

File Description:
##  Server-sent events: an answer kept open, written from any thread
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/net/http/events.hpp"
#include <exception>

/*
 * Always through the loop, even from its thread: the events keep their order and the callback of a lost
 * connection never runs inside send(), where its caller may hold a lock or walk a list of streams
*/
_nodiscard bool x::net::EventStream::State::write(std::string bytes)
{
    const std::lock_guard held(this->gate->lock);
    x::net::Loop* loop = this->gate->loop;

    if (loop == nullptr || !this->open) return false;

    const std::size_t counted = loop->inside() ? 0 : bytes.size();

    // A loop that does not keep up with the other threads: the limit of a client that does not read
    if (counted > 0 && this->posted > this->backlog) {
        this->open = false;
        loop->post([state = this->shared_from_this()] {
            if (const std::shared_ptr<x::net::Stream> alive = state->stream.lock()) alive->abort();
        });
        return false;
    }
    this->posted += counted;
    loop->post([state = this->shared_from_this(), data = std::move(bytes), counted] {
        const std::shared_ptr<x::net::Stream> alive = state->stream.lock();

        state->posted -= counted;
        if (!alive) return;
        alive->send(data);
        if (alive->pending() > state->backlog) alive->abort(); // the client reads too slowly
    });
    return true;
}

void x::net::EventStream::State::shut(void)
{
    const std::lock_guard held(this->gate->lock);

    if (!this->open.exchange(false) || this->gate->loop == nullptr) return;
    this->gate->loop->post([state = this->shared_from_this()] {
        if (const std::shared_ptr<x::net::Stream> alive = state->stream.lock()) alive->close();
    });
}

void x::net::EventStream::State::end(void)
{
    std::function<void(void)> callback;

    this->open = false;
    {
        const std::lock_guard held(this->lock);

        if (this->ended) return;
        this->ended = true;
        callback = std::move(this->closed);
        this->closed = nullptr;
    }
    try {
        if (callback) callback();
    } catch (const std::exception&) {
        return; // utils::exception::IException included
    }
}

bool x::net::EventStream::send(std::string_view event, std::string_view data, std::string_view id)
{
    static constexpr std::string_view breaks = "\r\n";
    std::string bytes;

    if (event.find_first_of(breaks) != std::string_view::npos || id.find_first_of(breaks) != std::string_view::npos) return false;
    if (!event.empty()) bytes.append("event: ").append(event).append("\n");
    if (!id.empty()) bytes.append("id: ").append(id).append("\n");
    // One "data:" line by line of the text, an empty text being one empty line
    while (true) {
        const std::size_t end = data.find_first_of(breaks);

        bytes.append("data: ").append(data.substr(0, end)).append("\n");
        if (end == std::string_view::npos) break;
        data.remove_prefix(end + (data.substr(end, 2) == breaks ? 2 : 1));
    }
    bytes += '\n';
    return this->_state->write(std::move(bytes));
}

bool x::net::EventStream::ping(void) // xstyle: ignore CPP-SINGLE-STATEMENT (state is private to the sources)
{
    return this->_state->write(": ping\n\n");
}

void x::net::EventStream::close(void) // xstyle: ignore CPP-SINGLE-STATEMENT (state is private to the sources)
{
    this->_state->shut();
}

void x::net::EventStream::onClose(std::function<void(void)> closed)
{
    {
        const std::lock_guard held(this->_state->lock);

        if (!this->_state->ended) {
            this->_state->closed = std::move(closed);
            return;
        }
    }
    if (closed) closed();
}

_nodiscard bool x::net::EventStream::open(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (state is private to the sources)
{
    return this->_state->open;
}

x::net::EventStream::EventStream(std::shared_ptr<State> state)
: _state{std::move(state)}
{
    /* Nothing */
}
