/*******************************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file Marionette.hpp

File Description:
##  The remote protocol of Firefox: a command, then its answer
\*******************************************************************************/

#ifndef X_TESTKIT_MARIONETTE_H
    #define X_TESTKIT_MARIONETTE_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "IChannel.hpp"              // x::testkit::IChannel
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <string_view>               // std::string_view
    #include <cstdint>                   // std::uint64_t
    #include <chrono>                    // std::chrono::milliseconds
    #include <memory>                    // std::unique_ptr
    #include <string>                    // std::string

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// Messages "<length>:<JSON>": [0, id, name, params] asked, [1, id, error, result] answered
class Marionette {
    private:
        std::unique_ptr<x::testkit::IChannel> _channel;
        std::chrono::milliseconds _timeout;
        std::string _buffer; // received, not yet read
        std::uint64_t _next = 0; // id of the next command

        // ---------- Pre-Function -------- //
        _nodiscard x::app::Value read_(void); // one message, throws Read on a silence, Parser on a wrong one

    public:
        static constexpr std::size_t MAX_MESSAGE = 64 * 1024 * 1024; // a screenshot of a long page fits

        // ---------- Pre-Function -------- //
        // The result of the command, throws InvalidAction with the error of the browser
        x::app::Value call(std::string_view name, const x::app::Value& params = x::app::Value::object());

        // ---------- Constructor --------- //
        // Reads the greeting: throws Parser when the other side is not Marionette
        explicit Marionette(std::unique_ptr<x::testkit::IChannel> channel, const std::chrono::milliseconds timeout = std::chrono::milliseconds{30000});
};

} // namespace end

#endif /* X_TESTKIT_MARIONETTE_H */
