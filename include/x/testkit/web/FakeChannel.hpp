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
##  @file FakeChannel.hpp

File Description:
##  A browser of a test: answers what its handler says, keeps what was asked
\*******************************************************************************/

#ifndef X_TESTKIT_FAKECHANNEL_H
    #define X_TESTKIT_FAKECHANNEL_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "IChannel.hpp"              // x::testkit::IChannel
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <functional>                // std::function
    #include <optional>                  // std::optional
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct MarionetteCommand {
    std::string name; // "WebDriver:Navigate"
    x::app::Value params;
};

//----------------------------------------------------------------//
/* TYPEDEF */
using MarionetteHandler = std::function<std::optional<x::app::Value>(const x::testkit::MarionetteCommand&)>; // nullopt: an error answer

//----------------------------------------------------------------//
/* CLASS */

// The greeting of Marionette, then one answer by command
class FakeChannel: public x::testkit::IChannel {
    private:
        x::testkit::MarionetteHandler _handler;
        std::vector<x::testkit::MarionetteCommand> _commands;
        std::string _in; // bytes sent, not yet a whole message
        std::string _out; // bytes to receive

        // ---------- Pre-Function -------- //
        void queue_(const x::app::Value& message);

    public:
        // ---------- Pre-Function -------- //
        void send(std::string_view bytes) override;
        _nodiscard std::size_t receive(std::span<char> out, const std::chrono::milliseconds timeout) override;

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::vector<x::testkit::MarionetteCommand>& commands(void) const {return this->_commands;};

        // ---------- Constructor --------- //
        explicit FakeChannel(x::testkit::MarionetteHandler handler);
};

} // namespace end

#endif /* X_TESTKIT_FAKECHANNEL_H */
