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
##  @file frames.cpp

File Description:
##  Framing of the messages, both ways
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/web/frames.hpp"
#include <charconv>

static constexpr std::size_t MAX_DIGITS = 10; // of a length

_noreturn static void wrong(const std::string& why)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "Marionette: " + why);
}

std::string x::testkit::frames::frame(const x::app::Value& message)
{
    const std::string body = message.dump();

    return std::to_string(body.size()) + ':' + body;
}

std::optional<x::app::Value> x::testkit::frames::take(std::string& buffer, const std::size_t limit)
{
    const std::size_t colon = buffer.find(':');
    std::size_t length = 0;

    if (colon == std::string::npos) {
        if (buffer.size() > MAX_DIGITS) wrong("no length");
        return std::nullopt;
    }
    const auto [end, error] = std::from_chars(buffer.data(), buffer.data() + colon, length);
    if (error != std::errc{} || end != buffer.data() + colon) wrong("not a length");
    if (length > limit) wrong("message too long");
    if (buffer.size() - colon - 1 < length) return std::nullopt;

    x::app::Value message = x::app::Value::parse(buffer.begin() + colon + 1, buffer.begin() + colon + 1 + length, nullptr, false);
    if (message.is_discarded()) wrong("not JSON");
    buffer.erase(0, colon + 1 + length);
    return message;
}
