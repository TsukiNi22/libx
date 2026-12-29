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
##  @file X11Request.cpp

File Description:
##  Reads what the owner of the X11 clipboard holds
\**************************************************************/

#define _Attribute
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/clipboard/backends.hpp"
#include "x/desktop/platform/linux/x11.hpp"
#include <optional>
#include <poll.h>
#include <chrono>

//----------------------------------------------------------------//
/* DEFINE */

#define ANSWER_TIMEOUT std::chrono::milliseconds(2000) // of the owner
#define TARGETS_LIMIT (64 * 1024)

using Clock = std::chrono::steady_clock;

//----------------------------------------------------------------//
/* STRUCT */

struct Property {
    std::string data; // bytes, or the longs of a format 32
    Atom type = 0;
    bool tooBig = false;
};

//----------------------------------------------------------------//
/* TOOLS */

// The next event of this type about our window, false after the deadline
_cold static bool wait_event(const x::desktop::X11Display& display, const int type, XEvent& event, const Clock::time_point deadline)
{
    while (!display.isBroken()) {
        while (display.x().pending(display.get()) > 0) {
            (void)display.x().nextEvent(display.get(), &event);
            if (event.type == type) return true;
        }

        const long long left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - Clock::now()).count();
        if (left <= 0) return false;
        struct pollfd fds = {ConnectionNumber(display.get()), POLLIN, 0};
        (void)::poll(&fds, 1, static_cast<int>(left));
    }
    return false;
}

// Reads then deletes the property, which tells an INCR owner to go on
_cold static Property take_property(const x::desktop::X11Display& display, const Window window, const Atom property, const std::size_t limit)
{
    unsigned char* data = nullptr;
    unsigned long count = 0;
    unsigned long left = 0;
    Property value;
    int format = 0;

    if (display.x().getWindowProperty(display.get(), window, property, 0, static_cast<long>(limit / 4 + 1), True, AnyPropertyType,
        &value.type, &format, &count, &left, &data) != Success) return value;
    const std::size_t size = count * (format == 32 ? sizeof(long) : format / 8);
    value.tooBig = left > 0 || (format == 8 && size > limit);
    if (data != nullptr) {
        if (!value.tooBig) value.data.assign(reinterpret_cast<const char*>(data), size);
        (void)display.x().free(data);
    }
    if (value.tooBig) (void)display.x().deleteProperty(display.get(), window, property);
    return value;
}

// The owner sends the value in pieces, each one announced by the property
_cold static x::desktop::Clip read_pieces(const x::desktop::X11Display& display, const Window window, const Atom property, const std::size_t limit)
{
    Clock::time_point deadline = Clock::now() + ANSWER_TIMEOUT; // of each piece, a long value takes many
    x::desktop::Clip clip = {x::desktop::ClipStatus::Failed, ""};
    XEvent event = {};

    while (wait_event(display, PropertyNotify, event, deadline)) {
        if (event.xproperty.atom != property || event.xproperty.state != PropertyNewValue) continue;
        const Property piece = take_property(display, window, property, limit);
        if (piece.tooBig || clip.data.size() + piece.data.size() > limit) return {x::desktop::ClipStatus::TooBig, ""};
        if (piece.data.empty()) {
            clip.status = x::desktop::ClipStatus::Ok;
            return clip;
        }
        clip.data += piece.data;
        deadline = Clock::now() + ANSWER_TIMEOUT;
    }
    return {x::desktop::ClipStatus::Failed, ""};
}

// Asks the owner for one target, on a connection of this call
_cold static x::desktop::Clip request(const x::desktop::X11Display& display, const char* target, const std::size_t limit)
{
    const x::desktop::X11Library& x = display.x();
    const Window window = x.createSimpleWindow(display.get(), display.root(), 0, 0, 1, 1, 0, 0, 0);
    const Atom property = display.atom("X_DESKTOP_REQUEST");
    x::desktop::Clip clip = {x::desktop::ClipStatus::Failed, ""};
    XEvent event = {};

    (void)x.selectInput(display.get(), window, PropertyChangeMask);
    (void)x.convertSelection(display.get(), display.atom("CLIPBOARD"), display.atom(target), property, window, CurrentTime);
    if (wait_event(display, SelectionNotify, event, Clock::now() + ANSWER_TIMEOUT)) {
        if (event.xselection.property == 0) {
            clip.status = x::desktop::ClipStatus::Missing;
        } else {
            const Property value = take_property(display, window, property, limit);
            if (value.type == display.atom("INCR")) clip = read_pieces(display, window, property, limit);
            else if (value.tooBig) clip.status = x::desktop::ClipStatus::TooBig;
            else clip = {x::desktop::ClipStatus::Ok, value.data};
        }
    }
    (void)x.destroyWindow(display.get(), window);
    return clip;
}

//----------------------------------------------------------------//
/* FUNCTION */

std::vector<std::string> x::desktop::x11_targets(void)
{
    std::string error;
    const x::desktop::X11Display display(error);
    std::vector<std::string> types;

    if (!display.isOpen()) return types;

    const x::desktop::Clip targets = request(display, "TARGETS", TARGETS_LIMIT);
    if (targets.status != x::desktop::ClipStatus::Ok) return types;
    const Atom* atoms = reinterpret_cast<const Atom*>(targets.data.data());
    for (std::size_t i = 0; i < targets.data.size() / sizeof(Atom); ++i) {
        char* name = display.x().getAtomName(display.get(), atoms[i]);
        if (name == nullptr) continue;
        types.emplace_back(name);
        (void)display.x().free(name);
    }
    return types;
}

x::desktop::Clip x::desktop::x11_request(std::string_view type, const std::size_t limit)
{
    std::string error;
    const x::desktop::X11Display display(error);

    if (!display.isOpen()) return {x::desktop::ClipStatus::Failed, ""};
    if (type != X_CLIPBOARD_TEXT) return request(display, std::string(type).c_str(), limit);

    // A text is UTF8_STRING on X11, STRING for the old programs
    x::desktop::Clip clip = request(display, "UTF8_STRING", limit);
    if (clip.status == x::desktop::ClipStatus::Missing) clip = request(display, "STRING", limit);
    return clip;
}
