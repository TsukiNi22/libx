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
##  @file Marionette.cpp

File Description:
##  One command at a time, then its answer
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/web/Marionette.hpp"
#include "x/testkit/web/frames.hpp"
#include <array>

_noreturn static void refused(const std::string_view name, const x::app::Value& error)
{
    const std::string why = error.is_object() ? error.value("error", "") + ": " + error.value("message", "") : error.dump();

    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "Marionette: " + std::string(name) + ": " + why);
}

x::testkit::Marionette::Marionette(std::unique_ptr<x::testkit::IChannel> channel, const std::chrono::milliseconds timeout)
: _channel{std::move(channel)}, _timeout{timeout}
{
    const x::app::Value greeting = this->read_();

    if (!greeting.is_object() || greeting.value("applicationType", "") != "gecko" || greeting.value("marionetteProtocol", 0) != 3)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "Marionette: unknown greeting: " + greeting.dump());
}

x::app::Value x::testkit::Marionette::read_(void)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + this->_timeout;
    std::array<char, 65536> chunk;

    while (true) {
        std::optional<x::app::Value> message = x::testkit::frames::take(this->_buffer, x::testkit::Marionette::MAX_MESSAGE);
        if (message) return std::move(*message);

        const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(end - std::chrono::steady_clock::now());
        // The browser is silent for too long
        if (left.count() <= 0)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "Marionette: no answer");
        this->_buffer.append(chunk.data(), this->_channel->receive(chunk, left));
    }
}

x::app::Value x::testkit::Marionette::call(std::string_view name, const x::app::Value& params)
{
    const std::uint64_t id = this->_next++;

    this->_channel->send(x::testkit::frames::frame({0, id, name, params}));
    while (true) {
        x::app::Value message = this->read_();

        // Not the answer of this command (a late one of a command that timed out)
        if (!message.is_array() || message.size() != 4 || message[0] != 1 || message[1] != id) continue;
        if (!message[2].is_null()) refused(name, message[2]);
        return std::move(message[3]);
    }
}
