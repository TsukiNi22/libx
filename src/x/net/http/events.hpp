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
##  @file events.hpp

File Description:
##  State of an events stream, shared by the server and by its EventStream
\**************************************************************/

#ifndef X_NET_HTTP_EVENTS_H
    #define X_NET_HTTP_EVENTS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>             // _nodiscard
    #include "x/net/http/EventStream.hpp"  // x::net::EventStream
    #include "x/net/loop/Stream.hpp"       // x::net::Stream, Loop
    #include <functional>                  // std::function
    #include <cstddef>                     // std::size_t
    #include <memory>                      // std::shared_ptr, std::enable_shared_from_this
    #include <atomic>                      // std::atomic
    #include <string>                      // std::string
    #include <mutex>                       // std::mutex

namespace x::net::detail { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// What another thread reaches the loop of a server through, cut when the server goes away
struct Gate {
    std::mutex lock;
    x::net::Loop* loop = nullptr;
};

} // namespace end

//----------------------------------------------------------------//
/* STRUCT */
struct x::net::EventStream::State: std::enable_shared_from_this<x::net::EventStream::State> {
    std::shared_ptr<x::net::detail::Gate> gate;
    std::weak_ptr<x::net::Stream> stream;
    std::size_t backlog = 0; // bytes waiting before the client is dropped
    std::atomic<std::size_t> posted = 0; // of the other threads, not handed to the stream yet
    std::atomic<bool> open = true;
    std::mutex lock; // of `closed` and `ended`
    std::function<void(void)> closed;
    bool ended = false;

    _nodiscard bool write(std::string bytes); // from any thread, false: closed
    void shut(void); // from any thread: what was written before is sent, then closed
    void end(void); // the connection is gone
};

#endif /* X_NET_HTTP_EVENTS_H */
