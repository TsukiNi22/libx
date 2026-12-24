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
##  @file Driver.hpp

File Description:
##  What a browser is asked through its protocol: BiDi or CDP
\**************************************************************/

#ifndef X_EYES_DRIVER_H
    #define X_EYES_DRIVER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "Channel.hpp"                  // x::eyes::Channel
    #include "keys.hpp"                     // x::eyes::KeyChord
    #include <x/eyes/browser/Browser.hpp>   // x::eyes::Tab, x::eyes::BrowserEvent
    #include <string_view>                  // std::string_view
    #include <filesystem>                   // std::filesystem::path
    #include <functional>                   // std::function
    #include <optional>                     // std::optional
    #include <chrono>                       // std::chrono::milliseconds
    #include <memory>                       // std::unique_ptr
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace x::eyes { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * Calls from several threads allowed. A false or a nullopt comes with `error` filled. event() runs on the thread
 * of the channel: it posts, it never calls
*/
class Driver {
    public:
        using Emit = std::function<void(x::eyes::BrowserEvent)>;

        // ---------- Pre-Function -------- //
        _nodiscard virtual bool attach(const std::filesystem::path& downloads, std::string& error) = 0; // session and events
        _nodiscard virtual std::string newWindow(const bool isolated, std::string& error) = 0;
        _nodiscard virtual bool close(const std::string& tab, std::string& error) = 0;
        _nodiscard virtual std::optional<std::vector<x::eyes::Tab>> tabs(std::string& error) = 0;
        _nodiscard virtual bool navigate(const std::string& tab, const std::string& url, std::string& error) = 0;
        // The function run in a world apart of the page with one text, its text back
        _nodiscard virtual std::optional<std::string> evaluate(const std::string& tab, std::string_view function, const std::string& input,
            std::string& error) = 0;
        _nodiscard virtual bool click(const std::string& tab, const int x, const int y, std::string& error) = 0;
        _nodiscard virtual bool wheel(const std::string& tab, const int x, const int y, const int dy, std::string& error) = 0;
        _nodiscard virtual bool insert(const std::string& tab, std::string_view text, std::string& error) = 0; // where the focus is
        _nodiscard virtual bool press(const std::string& tab, const x::eyes::KeyChord& chord, std::string& error) = 0;
        _nodiscard virtual std::optional<std::string> screenshot(const std::string& tab, std::string& error) = 0; // of the view, PNG
        virtual void event(const std::string& method, const x::app::Value& params, const std::string& session) = 0;
        virtual void stop(void) = 0; // asks the browser to leave

        // ----------- Destructor --------- //
        virtual ~Driver() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::unique_ptr<x::eyes::Driver> make_bidi_driver(x::eyes::Channel& channel, const std::chrono::milliseconds timeout,
    x::eyes::Driver::Emit emit);
_nodiscard std::unique_ptr<x::eyes::Driver> make_cdp_driver(x::eyes::Channel& channel, const std::chrono::milliseconds timeout,
    x::eyes::Driver::Emit emit);

} // namespace end

#endif /* X_EYES_DRIVER_H */
