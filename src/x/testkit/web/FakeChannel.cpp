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
##  @file FakeChannel.cpp

File Description:
##  The browser side of Marionette, answered by a handler
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/web/FakeChannel.hpp"
#include "x/testkit/web/Marionette.hpp"
#include "x/testkit/web/frames.hpp"
#include <algorithm>

x::testkit::FakeChannel::FakeChannel(x::testkit::MarionetteHandler handler)
: _handler{std::move(handler)}
{
    this->queue_({{"applicationType", "gecko"}, {"marionetteProtocol", 3}});
}

void x::testkit::FakeChannel::queue_(const x::app::Value& message) // xstyle: ignore CPP-SINGLE-STATEMENT (uses the private frames.hpp)
{
    this->_out += x::testkit::frames::frame(message);
}

void x::testkit::FakeChannel::send(std::string_view bytes)
{
    this->_in += bytes;
    while (const std::optional<x::app::Value> message = x::testkit::frames::take(this->_in, x::testkit::Marionette::MAX_MESSAGE)) {
        if (!message->is_array() || message->size() != 4 || !(*message)[2].is_string())
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "FakeChannel: not a command");

        this->_commands.push_back({(*message)[2].get<std::string>(), (*message)[3]});
        const std::optional<x::app::Value> result = this->_handler ? this->_handler(this->_commands.back()) : std::optional<x::app::Value>(x::app::Value::object());

        if (result) this->queue_({1, (*message)[1], nullptr, *result});
        else this->queue_({1, (*message)[1], {{"error", "unknown error"}, {"message", "refused by the test"}}, nullptr});
    }
}

std::size_t x::testkit::FakeChannel::receive(std::span<char> out, _unused const std::chrono::milliseconds timeout)
{
    const std::size_t size = std::min(out.size(), this->_out.size());

    (void)this->_out.copy(out.data(), size);
    this->_out.erase(0, size);
    return size;
}
