/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file delivery.hpp

File Description:
##  Sending which is told: whole messages, acknowledged once written, sent again after a cut, never twice
\**************************************************************/

#ifndef X_APP_DELIVERY_H
    #define X_APP_DELIVERY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard, _cold
    #include "x/app/settings/access.hpp"    // x::app::Value
    #include <string_view>                  // std::string_view
    #include <functional>                   // std::function
    #include <optional>                     // std::optional
    #include <cstddef>                      // std::size_t
    #include <cstdint>                      // std::uint64_t
    #include <chrono>                       // std::chrono::milliseconds
    #include <string>                       // std::string
    #include <vector>                       // std::vector
    #include <deque>                        // std::deque

    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_DELIVERY_STREAMS 64 // senders an Inbox remembers, the one silent for the longest is forgotten first

/*
 * Over any connection which keeps the order (WebSocket, x::xid, a socket), as JSON objects:
 *   {"t":"x-msg","s":sender,"n":number,"p":part,"data":text,"end":true}   "end" on the last part only
 *   {"t":"x-ack","s":sender,"n":number}                                  received AND written
 *   {"t":"x-ack","s":sender,"n":number,"error":why}                      refused, never written
 *   {"t":"x-ping"} {"t":"x-pong"}                                        to see that the other side still answers
 *                                                                        (x-pong answers a part which is not the last too)
 * The web side is x.delivery of web/components/delivery.js, the Java one x.xid.Delivery: same messages
*/

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct DeliveryLimits {
    std::size_t part = 32 * 1024;           // bytes of text of one part: fits a frame of x::xid once escaped
    std::size_t message = 8 * 1024 * 1024;  // of one message
    std::size_t queued = 32 * 1024 * 1024;  // of all the messages not acknowledged yet
};

// What became of one message
struct Delivery {
    std::uint64_t number = 0;
    std::string data{};     // the message, to give it back to its field when refused
    std::string error{};    // empty: received and written
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * The sending side: a message is kept until the other side says it wrote it
 * One thread at a time. Loop: write next() until it gives nothing, give what is received to acknowledge(), and after
 * a new connection call reconnected(). No acknowledgement nor x-pong for some seconds: the connection is dead
*/
class Outbox {
    private:
        struct Item {
            std::uint64_t number = 0;
            std::string data{};
        };

        x::app::DeliveryLimits _limits{};
        std::deque<Item> _items{};  // not acknowledged, oldest first
        std::string _sender{};
        std::uint64_t _next = 1;    // number of the next message pushed
        std::size_t _bytes = 0;     // of _items
        std::size_t _item = 0;      // the one being written
        std::size_t _offset = 0;    // of its data, written
        std::uint64_t _part = 0;

    public:
        // ---------- Pre-Function -------- //
        // Its number. Throws InvalidArgument (not UTF-8: binary data goes as base64), OutOfBounds (too long, or too much waits)
        std::uint64_t push(std::string data);
        // The next object to write, nullopt: all written, the acknowledgements awaited
        _nodiscard std::optional<x::app::Value> next(void);
        // Gives what was received: the message it settles, nullopt for anything else
        std::optional<x::app::Delivery> acknowledge(const x::app::Value& received);
        _nodiscard std::vector<std::string> unsent(void) const; // not acknowledged, oldest first
        _nodiscard x::app::Value save(void) const; // to resume after a restart of this side
        void restore(const x::app::Value& state); // throws Parser

        // ------------ Function ---------- //
        // All that is not acknowledged is written again, from its start
        inline void reconnected(void) {this->_item = this->_offset = 0; this->_part = 0;};

        /* getter */
        _nodiscard inline std::size_t pending(void) const       {return this->_items.size();}; // not acknowledged
        _nodiscard inline const std::string& sender(void) const {return this->_sender;};

        // ---------- Constructor --------- //
        // A new sender, known to the other side by a random name
        _cold explicit Outbox(const x::app::DeliveryLimits& limits = {});
};

// The receiving side: writes each message once, whole, and says so
class Inbox {
    private:
        struct Sender {
            std::string name{};
            std::uint64_t written = 0;  // number of the last message written
            std::uint64_t number = 0;   // of the one being received
            std::uint64_t part = 0;     // awaited
            std::string data{};
        };

        x::app::DeliveryLimits _limits{};
        std::deque<Sender> _senders{}; // the last heard first

        // ---------- Pre-Function -------- //
        _nodiscard Sender& sender_(const std::string& name);

    public:
        // ---------- Pre-Function -------- //
        // Gives what was received: the object to send back, nullopt when there is none. `write` is called once per
        // message, with all of it; what it throws is told to the sender, and the message counts as not written
        _nodiscard std::optional<x::app::Value> receive(const x::app::Value& received,
            const std::function<void(std::string_view data)>& write);
        _nodiscard x::app::Value save(void) const; // kept across a restart: a message written is not written again
        void restore(const x::app::Value& state); // throws Parser

        // ---------- Constructor --------- //
        _cold explicit Inbox(const x::app::DeliveryLimits& limits = {});
};

// The delay before each try to connect again: doubled each time, up to a ceiling
class Backoff {
    private:
        std::chrono::milliseconds _first;
        std::chrono::milliseconds _most;
        std::chrono::milliseconds _next;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::chrono::milliseconds next(void);

        // ------------ Function ---------- //
        // Connected, or the network changed: the next try is soon again
        inline void reset(void) {this->_next = this->_first;};

        // ---------- Constructor --------- //
        explicit Backoff(const std::chrono::milliseconds first = std::chrono::milliseconds(500),
            const std::chrono::milliseconds most = std::chrono::seconds(30));
};

} // namespace end

#endif /* X_APP_DELIVERY_H */
