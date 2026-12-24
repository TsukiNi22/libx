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
##  @file EventStream.hpp

File Description:
##  Server-sent events: an answer kept open, written from any thread
\**************************************************************/

#ifndef X_NET_EVENTSTREAM_H
    #define X_NET_EVENTSTREAM_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <functional>       // std::function
    #include <memory>           // std::shared_ptr

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * The text/event-stream answer of a route of Server::events(). Given as a shared pointer: keep it to send later,
 * from any thread. The connection ends with close(), when the client leaves, when the server is destroyed, or
 * when the client reads too slowly (more than the limit waiting)
*/
class EventStream {
    // xstyle: ignore-next 1 CPP-ACCESS-ORDER (the source builds it, declared public)
    public:
        struct State; // defined by the server

        // ---------- Pre-Function -------- //
        // Queued, never blocks. `event` empty: "message" for the client. Line breaks of `data` become several
        // "data:" lines, those of `event` and `id` are refused (false). false: the stream is closed
        bool send(std::string_view event, std::string_view data, std::string_view id = {});
        bool ping(void); // a comment line: keeps proxies and the client awake
        void close(void);
        void onClose(std::function<void(void)> closed); // once, on the thread of the loop; already closed: at once
        _nodiscard bool open(void) const;

        // ---------- Constructor --------- //
        explicit EventStream(std::shared_ptr<State> state);

    private:
        std::shared_ptr<State> _state;
};

} // namespace end

#endif /* X_NET_EVENTSTREAM_H */
