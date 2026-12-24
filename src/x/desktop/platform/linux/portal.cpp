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
##  @file portal.cpp

File Description:
##  Requests of xdg-desktop-portal: the call, then its Response signal
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/portal.hpp"
#include <algorithm>
#include <unistd.h>
#include <atomic>
#include <format>

//----------------------------------------------------------------//
/* DEFINE */
#define REQUEST_INTERFACE "org.freedesktop.portal.Request"

//----------------------------------------------------------------//
/* FUNCTION */

std::string x::desktop::portal_token(void)
{
    static std::atomic<unsigned int> count = 0;

    return std::format("libx_{}_{}", ::getpid(), ++count);
}

std::uint32_t x::desktop::portal_version(x::desktop::SessionBus& bus, const std::string& interface)
{
    std::string error;
    const std::optional<std::vector<x::desktop::BusValue>> answer = bus.call(
        {PORTAL_SERVICE, PORTAL_PATH, "org.freedesktop.DBus.Properties", "Get"}, {interface, std::string("version")}, error);

    if (!answer || answer->empty() || answer->front().items.empty()) return 0;
    return static_cast<std::uint32_t>(answer->front().items.front().number);
}

std::optional<x::desktop::BusValue> x::desktop::portal_request(x::desktop::SessionBus& bus, const std::string& interface, const std::string& member,
    std::vector<x::desktop::BusArgument> arguments, x::desktop::BusOptions options, const std::chrono::milliseconds wait, std::string& error)
{
    const std::string token = x::desktop::portal_token();
    std::string sender = bus.uniqueName();

    if (sender.empty()) {
        error = "the session bus is gone";
        return std::nullopt;
    }
    sender.erase(0, 1); // ':'
    std::replace(sender.begin(), sender.end(), '.', '_');

    // Subscribed before the call: the answer may come at once
    const std::string path = std::string(PORTAL_PATH) + "/request/" + sender + "/" + token;
    const std::string rule = "type='signal',interface='" REQUEST_INTERFACE "',member='Response',path='" + path + "'";
    if (!bus.call({"org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "AddMatch"}, {rule}, error)) return std::nullopt;
    options.emplace_back("handle_token", token);
    arguments.emplace_back(std::move(options));
    if (!bus.call({PORTAL_SERVICE, PORTAL_PATH, interface, member}, arguments, error)) return std::nullopt;

    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + wait;
    while (std::chrono::steady_clock::now() < deadline && bus.isConnected()) {
        const std::optional<x::desktop::BusMessage> message = bus.next(std::chrono::milliseconds(100));
        if (!message || message->member != "Response" || message->path != path || message->values.size() < 2) continue;
        if (message->values[0].number == 0) return message->values[1];
        error = member + (message->values[0].number == 1 ? ": cancelled by the user" : ": refused by the portal");
        return std::nullopt;
    }

    // Its dialog is taken away
    std::string closing;
    (void)bus.call({PORTAL_SERVICE, path, REQUEST_INTERFACE, "Close"}, {}, closing);
    error = member + ": no answer from the portal";
    return std::nullopt;
}
