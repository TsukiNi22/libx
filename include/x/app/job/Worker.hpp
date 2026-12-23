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
##  @file Worker.hpp

File Description:
##  Tasks run in order on their own thread, and the bytes a sender has waiting
\**************************************************************/

#ifndef X_APP_WORKER_H
    #define X_APP_WORKER_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include <condition_variable>   // std::condition_variable, std::condition_variable_any
    #include <functional>           // std::function
    #include <cstddef>              // std::size_t
    #include <atomic>               // std::atomic
    #include <thread>               // std::jthread
    #include <string>               // std::string
    #include <deque>                // std::deque
    #include <mutex>                // std::mutex

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// Bytes one sender has queued and not handled yet, bounded. Thread safe
class Backlog {
    private:
        std::atomic<std::size_t> _bytes = 0;
        std::size_t _limit;

    public:
        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::size_t bytes(void) const {return this->_bytes.load();};
        /* tools */
        // false: past the limit, nothing is counted
        _nodiscard inline bool add(const std::size_t bytes)
        {
            std::size_t current = this->_bytes.load();
            do {
                if (bytes > this->_limit - current) return false;
            } while (!this->_bytes.compare_exchange_weak(current, current + bytes));
            return true;
        };
        inline void done(const std::size_t bytes) {this->_bytes -= bytes;}; // of an add() that returned true

        // ---------- Constructor --------- //
        explicit Backlog(const std::size_t limit): _limit{limit} { /* Nothing */ };
};

/*
 * Runs what would block the thread that receives (disk, digests, key derivation): one task at a time, in the
 * order they were posted. The destructor runs what is left then joins
*/
class Worker {
    private:
        std::deque<std::function<void(void)>> _tasks;
        std::mutex _lock;
        std::condition_variable_any _ready; // a task, or the end
        std::condition_variable _idle; // nothing left
        std::function<void(const std::string&)> _failed;
        bool _busy = false;
        std::jthread _thread; // last: joined before what it reads is destroyed

        // ---------- Pre-Function -------- //
        void run_(const std::stop_token& stop);

    public:
        // ---------- Pre-Function -------- //
        void post(std::function<void(void)> task); // from any thread
        void wait(void); // until every posted task is done. Never from a task

        // ---------- Constructor --------- //
        // `failed` gets the message of a task that threw, on the thread of the worker
        explicit Worker(std::function<void(const std::string&)> failed = {});
        Worker(const Worker& other) = delete;

        // ------------ Operator ---------- //
        Worker& operator=(const Worker& other) = delete;
};

} // namespace end

#endif /* X_APP_WORKER_H */
