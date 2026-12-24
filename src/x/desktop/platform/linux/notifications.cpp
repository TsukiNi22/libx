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
##  @file notifications.cpp

File Description:
##  Notifications read on the session bus, as a monitor of it
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/notifications/Notifications.hpp"
#include "x/desktop/platform/linux/dbus.hpp"
#include <thread>
#include <mutex>
#include <deque>

//----------------------------------------------------------------//
/* DEFINE */

#define LISTEN_STEP std::chrono::milliseconds(200) // the stop is seen between two of them
#define SAME_NOTICE std::chrono::milliseconds(200) // passed on by a second service of the desktop

//----------------------------------------------------------------//
/* STRUCT */

struct x::desktop::Notifications::Impl {
    std::function<void(const x::desktop::Notice&)> listener;
    std::unique_ptr<x::desktop::SessionBus> bus;
    std::deque<x::desktop::Notice> notices;
    x::desktop::Notice last;
    std::size_t kept = 0;
    std::string error;
    mutable std::mutex lock;
    std::jthread thread; // last: stopped before the rest goes
};

//----------------------------------------------------------------//
/* TOOLS */

// nullopt: another message
_cold static std::optional<x::desktop::Notice> notice_of(const x::desktop::BusMessage& message)
{
    // Notify(app, replaced, icon, summary, body, actions, hints, timeout)
    if (message.interface == "org.freedesktop.Notifications" && message.member == "Notify" && message.values.size() >= 5)
        return x::desktop::Notice{message.values[0].text, message.values[3].text, message.values[4].text, std::chrono::system_clock::now()};
    // AddNotification(app, id, {title, body})
    if (message.interface == "org.gtk.Notifications" && message.member == "AddNotification" && message.values.size() >= 3) {
        const x::desktop::BusValue* title = x::desktop::bus_option(message.values[2], "title");
        const x::desktop::BusValue* body = x::desktop::bus_option(message.values[2], "body");
        return x::desktop::Notice{message.values[0].text, title != nullptr ? title->text : "", body != nullptr ? body->text : "",
            std::chrono::system_clock::now()};
    }
    return std::nullopt;
}

// Impl is private to the class: deduced, not named
template<typename State>
_cold static void listen(State& impl, const std::stop_token& stop)
{
    while (!stop.stop_requested()) {
        const std::optional<x::desktop::BusMessage> message = impl.bus->next(LISTEN_STEP);

        if (!message) {
            if (impl.bus->isConnected()) continue;
            const std::scoped_lock guard(impl.lock);
            impl.error = "the session bus is gone";
            return;
        }

        const std::optional<x::desktop::Notice> notice = notice_of(*message);
        if (!notice) continue;
        {
            const std::scoped_lock guard(impl.lock);
            const bool again = notice->title == impl.last.title && notice->body == impl.last.body
                && notice->at - impl.last.at < SAME_NOTICE;
            impl.last = *notice;
            if (again) continue;
            impl.notices.push_back(*notice);
            while (impl.notices.size() > impl.kept)
                impl.notices.pop_front();
        }
        if (impl.listener) impl.listener(*notice);
    }
}

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::Notifications::Notifications(std::function<void(const x::desktop::Notice&)> listener, const std::size_t kept):
    _impl{std::make_unique<Impl>()}
{
    const std::vector<std::string> rules = {
        "type='method_call',interface='org.freedesktop.Notifications',member='Notify'",
        "type='method_call',interface='org.gtk.Notifications',member='AddNotification'",
    };

    this->_impl->listener = std::move(listener);
    this->_impl->kept = kept;
    this->_impl->bus = x::desktop::connect_session_bus(this->_impl->error);
    if (!this->_impl->bus) return;
    // Nothing is sent from this connection afterwards: a monitor only reads
    if (!this->_impl->bus->call({"org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus.Monitoring", "BecomeMonitor"},
            {rules, std::uint32_t{0}}, this->_impl->error)) {
        this->_impl->bus.reset();
        return;
    }
    this->_impl->error.clear();
    this->_impl->thread = std::jthread([impl = this->_impl.get()](const std::stop_token stop) {listen(*impl, stop);});
}

x::desktop::Notifications::~Notifications() = default;

std::vector<x::desktop::Notice> x::desktop::Notifications::recent(void) const
{
    const std::scoped_lock guard(this->_impl->lock);

    return {this->_impl->notices.begin(), this->_impl->notices.end()};
}

std::string x::desktop::Notifications::error(void) const
{
    const std::scoped_lock guard(this->_impl->lock);

    return this->_impl->error;
}
