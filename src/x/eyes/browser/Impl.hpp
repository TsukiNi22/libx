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
##  @file Impl.hpp

File Description:
##  State of a browser, shared by its sources
\**************************************************************/

#ifndef X_EYES_IMPL_H
    #define X_EYES_IMPL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "Channel.hpp"                  // x::eyes::Channel
    #include "Driver.hpp"                   // x::eyes::Driver
    #include <x/app/settings/Document.hpp>  // x::app::Value
    #include <x/eyes/browser/Browser.hpp>   // x::eyes::Browser
    #include <x/app/process/Command.hpp>    // x::app::Command
    #include <condition_variable>           // std::condition_variable
    #include <filesystem>                   // std::filesystem::path
    #include <functional>                   // std::function
    #include <optional>                     // std::optional
    #include <atomic>                       // std::atomic
    #include <thread>                       // std::thread
    #include <memory>                       // std::shared_ptr
    #include <string>                       // std::string
    #include <mutex>                        // std::mutex
    #include <deque>                        // std::deque

namespace x::eyes { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// One run of the browser. The channel is destroyed first: no event reaches a driver gone
struct BrowserSession {
    std::unique_ptr<x::eyes::Driver> driver;
    x::eyes::Channel channel;
};

// Events waiting for the listener, told on their own thread: it may call the browser
struct Mailbox {
    std::mutex mutex;
    std::condition_variable arrived;
    std::deque<x::eyes::BrowserEvent> events;
    std::function<void(const x::eyes::BrowserEvent&)> listener;
    bool leaving = false;

    void post(x::eyes::BrowserEvent event);
};

struct Browser::Impl {
    x::eyes::BrowserOptions options;
    std::mutex life; // one start or stop at a time
    mutable std::mutex mutex; // session, error
    std::shared_ptr<x::eyes::BrowserSession> session;
    std::string error;
    std::shared_ptr<x::app::Command> process; // its channel kept by the run
    std::filesystem::path profile;
    bool fresh = false; // the profile is made here, and removed
    std::atomic<bool> stopping = false;
    std::atomic<bool> lost = false; // the browser left on its own
    std::atomic<bool> frozen = false;
    std::shared_ptr<x::eyes::Mailbox> mailbox;
    std::thread events;

    bool fail(std::string reason); // kept for error(), returns false
    // The run while the browser is there, else nullptr and error() set. `action`: refused while frozen
    _nodiscard std::shared_ptr<x::eyes::BrowserSession> use(const bool action);
    // The page script on a tab, nullopt: error() set
    _nodiscard std::optional<x::app::Value> script(x::eyes::BrowserSession& run, std::string_view tab, const x::app::Value& arguments);
};

} // namespace end

#endif /* X_EYES_IMPL_H */
