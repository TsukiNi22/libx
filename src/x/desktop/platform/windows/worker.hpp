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
##  @file worker.hpp

File Description:
##  A thread of its own for what belongs to one: COM, a desktop
\**************************************************************/

#ifndef X_DESKTOP_WORKER_H
    #define X_DESKTOP_WORKER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>     // _cold
    #include <condition_variable>  // std::condition_variable_any
    #include <functional>          // std::function
    #include <thread>              // std::jthread
    #include <memory>              // std::unique_ptr
    #include <future>              // std::packaged_task
    #include <mutex>               // std::mutex
    #include <deque>               // std::deque

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// Of a COM object: released with it
struct ComRelease {
    template <typename Object>
    void operator()(Object* object) const {object->Release();};
};

template <typename Object>
using Com = std::unique_ptr<Object, x::desktop::ComRelease>;

//----------------------------------------------------------------//
/* CLASS */

// Runs the tasks one at a time on its thread, between begin and end
class Worker {
    private:
        std::mutex _lock;
        std::condition_variable_any _wake;
        std::deque<std::packaged_task<void()>> _tasks;
        std::jthread _thread; // last: started when the others are ready

        // ---------- Pre-Function -------- //
        void loop_(std::stop_token stop, const std::function<void(void)>& begin, const std::function<void(void)>& end);

    public:
        // ---------- Pre-Function -------- //
        void run(std::function<void(void)> task); // waits for its end, throws what it threw

        // ---------- Constructor --------- //
        _cold explicit Worker(std::function<void(void)> begin = {}, std::function<void(void)> end = {});
};

} // namespace end

#endif /* X_DESKTOP_WORKER_H */
