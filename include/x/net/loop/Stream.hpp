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
##  @file Stream.hpp

File Description:
##  TCP connection of a loop, over TLS when asked
\**************************************************************/

#ifndef X_NET_STREAM_H
    #define X_NET_STREAM_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _hot, _nodiscard
    #include "../socket/Socket.hpp"         // x::net::Socket, Peer
    #include "Loop.hpp"                     // x::net::Loop, Ready
    #include <x/security/tls/Session.hpp>   // x::security::Session, Bytes
    #include <string_view>                  // std::string_view
    #include <functional>                   // std::function
    #include <optional>                     // std::optional
    #include <cstddef>                      // std::size_t
    #include <memory>                       // std::shared_ptr, std::enable_shared_from_this
    #include <atomic>                       // std::atomic
    #include <string>                       // std::string

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * Kept alive by its loop until closed. send() and close() may come from any thread, the callbacks run on the
 * loop. A peer that does not read is dropped over `limit` bytes waiting
*/
class Stream: public std::enable_shared_from_this<x::net::Stream> {
    private:
        x::net::Loop& _loop;
        x::net::Socket _socket;
        std::optional<x::security::Session> _tls;
        x::net::Peer _peer;
        std::string _out; // bytes not written yet
        std::size_t _sent = 0; // of _out, already written
        std::function<void(void)> _onOpen;
        std::function<void(std::string_view)> _onData;
        std::function<void(const std::string&)> _onClose; // "" = closed normally
        std::function<bool(std::string&)> _source; // bytes asked as the peer reads them
        bool _closeAfter = false; // close() asked while a source was running
        std::atomic<std::size_t> _pending = 0;
        std::size_t _limit = 128 * 1024 * 1024;
        bool _opened = false;
        bool _closing = false; // flush, then close
        bool _closed = false;

        // ---------- Pre-Function -------- //
        void handle_(const x::net::Ready& ready);
        void receive_(void);
        void queue_(std::string_view data);
        void flush_(void);
        void pull_(void); // the next piece of the source
        void shut_(void); // nothing more is added: flushed, then closed, 2 s at most
        void finish_(const std::string& error);

    public:
        // ---------- Pre-Function -------- //
        void start(void); // on the loop: watched, onOpen after the handshake
        void send(std::string data);
        /*
         * On the loop. Bytes asked piece by piece, one each time the peer has read the ones before: `source`
         * fills a piece and returns false once it was the last. One source at a time; nothing else is sent
         * until it ended, close() waits for it
        */
        void pull(std::function<bool(std::string&)> source);
        void close(void); // once the bytes waiting are written, 2 s at most
        void abort(void); // at once

        // ------------ Function ---------- //
        /* callbacks: set on the loop, before the next event */
        inline void onOpen(std::function<void(void)> callback)                {this->_onOpen = std::move(callback);};
        inline void onData(std::function<void(std::string_view)> callback)    {this->_onData = std::move(callback);};
        inline void onClose(std::function<void(const std::string&)> callback) {this->_onClose = std::move(callback);};

        /* getter */
        _nodiscard inline std::size_t pending(void) const                            {return this->_pending.load();}; // back pressure
        _nodiscard inline const x::net::Peer& peer(void) const                       {return this->_peer;};
        _nodiscard inline x::net::Loop& loop(void) const                             {return this->_loop;};
        _nodiscard inline const std::optional<x::security::Session>& tls(void) const {return this->_tls;};

        // ---------- Constructor --------- //
        Stream(x::net::Loop& loop, x::net::Socket socket, std::optional<x::security::Session> tls, const x::net::Peer& peer);
};

} // namespace end

#endif /* X_NET_STREAM_H */
