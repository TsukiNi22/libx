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
##  @file TextWatch.hpp

File Description:
##  Watch of the clipboards that only answer when asked
\**************************************************************/

#ifndef X_DESKTOP_TEXTWATCH_H
    #define X_DESKTOP_TEXTWATCH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>    // _cold
    #include <condition_variable> // std::condition_variable_any
    #include <string_view>        // std::string_view
    #include <functional>         // std::function
    #include <optional>           // std::optional
    #include <cstddef>            // std::size_t
    #include <chrono>             // std::chrono::milliseconds
    #include <string>             // std::string
    #include <thread>             // std::jthread, std::stop_token
    #include <mutex>              // std::mutex

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using TextProbe = std::function<std::optional<std::string>(void)>; // the text now, nullopt = no change

//----------------------------------------------------------------//
/* CLASS */

// Asks the probe every period and tells each new text, never one given to wrote()
class TextWatch {
    private:
        std::mutex _lock;
        std::condition_variable_any _wake;
        std::optional<std::string> _own; // given by write(): not told
        std::jthread _thread; // last: stopped before what it uses dies

        // ---------- Pre-Function -------- //
        void run_(std::stop_token stoken, const x::desktop::TextProbe probe, const std::function<void(const std::string&)> changed, const std::chrono::milliseconds period, const std::size_t limit);

    public:
        // ---------- Pre-Function -------- //
        _cold void start(x::desktop::TextProbe probe, std::function<void(const std::string&)> changed, const std::chrono::milliseconds period, const std::size_t limit); // replaces the previous watch
        _cold void stop(void); // not waited for when called from changed
        _cold void wrote(std::string_view text); // before writing it
};

} // namespace end

#endif /* X_DESKTOP_TEXTWATCH_H */
