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
##  @file Loop.hpp

File Description:
##  One thread serving sockets and timers
\**************************************************************/

#ifndef X_NET_LOOP_H
    #define X_NET_LOOP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _nodiscard
    #include <functional>       // std::function
    #include <cstddef>          // std::size_t
    #include <memory>           // std::unique_ptr
    #include <chrono>           // std::chrono::milliseconds

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Ready {
    bool readable = false;
    bool writable = false;
    bool failed = false; // error or hang up
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Every callback runs on the thread of the loop. post() and invoke() are the doors of the other threads,
 * the other methods are for that thread (or before start()). A callback that throws is dropped
*/
class Loop {
    private:
        struct Impl;
        std::unique_ptr<Impl> _impl;

    public:
        // ---------- Pre-Function -------- //
        /* sockets */
        void watch(const int fd, std::function<void(const x::net::Ready&)> callback); // readable asked
        void wantWrite(const int fd, const bool wanted);
        void unwatch(const int fd);

        /* timers */
        std::size_t after(const std::chrono::milliseconds delay, std::function<void(void)> task);
        std::size_t every(const std::chrono::milliseconds period, std::function<void(void)> task);
        void cancel(const std::size_t id); // unknown id: nothing

        /* threads */
        void post(std::function<void(void)> task); // run soon on the loop
        void invoke(const std::function<void(void)>& task); // run on the loop and wait (at once when there, or when not started)
        _nodiscard bool inside(void) const; // on the thread of the loop

        /* life */
        void start(void); // its own thread
        void stop(void); // joined, nothing more is run

        // ------------ Operator ---------- //
        Loop& operator=(const Loop& other) = delete;

        // ---------- Constructor --------- //
        Loop(void); // throws SocketInit
        Loop(const Loop& other) = delete;

        // ----------- Destructor --------- //
        ~Loop();
};

} // namespace end

#endif /* X_NET_LOOP_H */
