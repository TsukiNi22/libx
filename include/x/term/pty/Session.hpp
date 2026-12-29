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
##  @file Session.hpp

File Description:
##  Terminal that stays while viewers attach and leave
\**************************************************************/

#ifndef X_TERM_SESSION_H
    #define X_TERM_SESSION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include "../vt/Vt.hpp"         // x::term::Vt
    #include "IPty.hpp"             // x::term::IPty, PtyOptions
    #include <condition_variable>   // std::condition_variable
    #include <string_view>          // std::string_view
    #include <functional>           // std::function
    #include <optional>             // std::optional
    #include <cstddef>              // std::size_t
    #include <cstdint>              // std::uint64_t
    #include <chrono>               // std::chrono::milliseconds
    #include <memory>               // std::unique_ptr
    #include <thread>               // std::jthread
    #include <string>               // std::string
    #include <atomic>               // std::atomic
    #include <mutex>                // std::mutex

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// Output of a session from an offset (bytes since its start)
struct SessionOutput {
    std::uint64_t from = 0; // offset of data, after the one asked when the oldest bytes were dropped
    std::uint64_t next = 0; // offset to ask next
    std::string data;
    bool closed = false; // nothing will follow next
};

// A session without its terminal, for the process started by exec in the place of this one: plain data to write down
struct SessionHandover {
    x::term::PtyHandover terminal;
    std::string output; // the last bytes written by the process
    std::string screen; // bytes that draw what was shown (Vt::replay)
    std::uint64_t base = 0; // offset of output[0]
    x::term::Size size;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * A terminal that stays: the process runs as long as the session, viewers attach, read from an offset and leave.
 * Its output is read by a thread of the session, the last bytes are kept and its screen is followed
*/
class Session {
    private:
        std::unique_ptr<x::term::IPty> _pty;
        x::term::Vt _screen;
        std::string _output; // the last bytes written by the process
        std::uint64_t _base = 0; // offset of _output[0]
        std::size_t _keep; // bytes of output kept
        bool _closed = false;
        std::atomic<bool> _releasing = false; // the reader stops without the end of the session
        std::function<void(void)> _listener;
        mutable std::mutex _mutex;
        mutable std::condition_variable _changed;
        std::jthread _reader;

        // ---------- Pre-Function -------- //
        void read_(std::stop_token stop);

    public:
        static constexpr std::size_t KEEP = 512 * 1024; // bytes of output kept by default

        // ---------- Pre-Function -------- //
        void start(const x::term::PtyOptions& options); // once; throws as IPty::start
        _nodiscard x::term::SessionOutput read(const std::uint64_t from, const std::chrono::milliseconds wait = {}) const; // waits for something after from
        _nodiscard x::term::SessionOutput attach(void) const; // for a new viewer: the screen redrawn, then read from next
        void resize(const x::term::Size size);
        void inspect(const std::function<void(const x::term::Vt&)>& reader) const; // the screen, locked for the call
        void listen(std::function<void(void)> listener); // told after each output and at the end, from the thread of the session
        /*
         * Handed over, the program going on: release() stops reading and gives the terminal away (nullopt: it can not,
         * ended or not started, and the session goes on; not from the listener); adopt() takes it in the place of
         * start(), the screen and the output kept as they were (false: it can not)
        */
        _nodiscard std::optional<x::term::SessionHandover> release(void);
        _nodiscard bool adopt(const x::term::SessionHandover& handover);

        // ------------ Function ---------- //
        void write(std::string_view bytes)                               {this->_pty->write(bytes);};
        void terminate(void)                                             {this->_pty->terminate();};
        _nodiscard std::optional<int> exitCode(void)                     {return this->_pty->exitCode();};
        _nodiscard std::optional<x::term::LineMode> lineMode(void) const {return this->_pty->lineMode();};

        // ---------- Constructor --------- //
        explicit Session(std::unique_ptr<x::term::IPty> pty, const std::size_t keep = Session::KEEP, const std::size_t history = 1000);

        // ----------- Destructor --------- //
        ~Session(); // the reader stopped, then what still runs killed with the terminal
};

} // namespace end

#endif /* X_TERM_SESSION_H */
