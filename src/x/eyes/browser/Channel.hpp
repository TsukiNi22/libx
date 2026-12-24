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
##  @file Channel.hpp

File Description:
##  JSON messages with ids between this program and a browser: its control
\**************************************************************/

#ifndef X_EYES_CHANNEL_H
    #define X_EYES_CHANNEL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include <x/app/settings/Document.hpp>  // x::app::Value
    #include <x/app/process/Command.hpp>    // x::app::Command
    #include <string_view>                  // std::string_view
    #include <functional>                   // std::function
    #include <optional>                     // std::optional
    #include <cstdint>                      // std::uint16_t
    #include <chrono>                       // std::chrono::milliseconds
    #include <memory>                       // std::shared_ptr
    #include <string>                       // std::string

namespace x::eyes { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// What the browser answered, or why nothing came
struct Answer {
    bool done = false;
    x::app::Value result;
    std::string error;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * One connection shared by every thread, each call waits its own answer. Over a websocket of the loopback
 * (Firefox), or over the channel of the process (Chromium), each message ended by a zero byte. The envelopes of
 * CDP and BiDi only differ by the session (CDP) and the form of errors, both read here
*/
class Channel {
    private:
        struct Impl;
        std::shared_ptr<Impl> _impl;

    public:
        // Events and end of the connection, told on the thread of the connection: never block there (post(), not call())
        using Listener = std::function<void(const std::string& method, const x::app::Value& params, const std::string& session)>;

        // ---------- Pre-Function -------- //
        _nodiscard bool connect(const std::uint16_t port, const std::string& path, const std::chrono::milliseconds timeout, std::string& error);
        void attach(std::shared_ptr<x::app::Command> process); // CommandOptions::channel, a browser gone fails the calls
        _nodiscard x::eyes::Answer call(const std::string& method, x::app::Value params, const std::chrono::milliseconds timeout, const std::string& session = "");
        void post(const std::string& method, x::app::Value params, const std::string& session = ""); // the answer is not waited
        void onEvent(x::eyes::Channel::Listener listener); // before connect() or attach()
        void onClosed(std::function<void(void)> callback); // before connect() or attach(), not called by close()
        _nodiscard bool isOpen(void) const;
        void close(void); // every waiting call fails

        // ------------ Operator ---------- //
        Channel& operator=(const Channel& other) = delete;

        // ---------- Constructor --------- //
        Channel(void); // throws SocketInit
        Channel(const Channel& other) = delete;

        // ----------- Destructor --------- //
        ~Channel();
};

} // namespace end

#endif /* X_EYES_CHANNEL_H */
