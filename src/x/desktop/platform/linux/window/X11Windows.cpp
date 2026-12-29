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
##  @file X11Windows.cpp

File Description:
##  Windows of an X11 desktop (EWMH)
\**************************************************************/

#define _Attribute
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/window/backends.hpp"
#include "x/desktop/platform/linux/x11.hpp"
#include <optional>
#include <cstring>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */

#define PROPERTY_LIMIT 4096 // 32 bit items of a property
#define SOURCE_PAGER 2 // the request comes from a pager: obeyed
#define STATE_REMOVE 0 // _NET_WM_STATE
#define EVERY_DESKTOP 0xFFFFFFFFUL // _NET_WM_DESKTOP of a sticky window

//----------------------------------------------------------------//
/* CLASS */

class X11Windows final: public x::desktop::IWindows {
    private:
        std::mutex _lock; // Xlib without XInitThreads
        std::unique_ptr<x::desktop::X11Display> _display;

        // ---------- Pre-Function -------- //
        _nodiscard std::string bytes_(const Window window, const Atom property, const Atom type) const;
        _nodiscard std::vector<unsigned long> numbers_(const Window window, const Atom property, const Atom type) const;
        _nodiscard std::optional<x::desktop::WindowInfo> describe_(const Window window) const;
        _nodiscard bool exists_(const Window window) const;
        void send_(const Window window, const char* message, const long (&data)[5]) const;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::WindowInfo> list(void) override;
        bool activate(const std::uint64_t id) override;
        bool place(const std::uint64_t id, const x::desktop::Rect& frame) override;
        bool close(const std::uint64_t id) override;
        bool moveToWorkspace(const std::uint64_t id, const int workspace) override;
        _nodiscard std::optional<std::uint64_t> focused(void) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "x11";};

        // ---------- Constructor --------- //
        explicit X11Windows(std::unique_ptr<x::desktop::X11Display> display): _display{std::move(display)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* FUNCTION */

std::string X11Windows::bytes_(const Window window, const Atom property, const Atom type) const
{
    const x::desktop::X11Library& x = this->_display->x();
    unsigned char* data = nullptr;
    unsigned long count = 0;
    unsigned long left = 0;
    std::string value;
    Atom actual = 0;
    int format = 0;

    if (x.getWindowProperty(this->_display->get(), window, property, 0, PROPERTY_LIMIT, False, type, &actual, &format, &count, &left, &data) != Success) return value;
    if (data != nullptr) {
        if (format == 8) value.assign(reinterpret_cast<const char*>(data), count);
        (void)x.free(data);
    }
    return value;
}

std::vector<unsigned long> X11Windows::numbers_(const Window window, const Atom property, const Atom type) const
{
    const x::desktop::X11Library& x = this->_display->x();
    std::vector<unsigned long> values;
    unsigned char* data = nullptr;
    unsigned long count = 0;
    unsigned long left = 0;
    Atom actual = 0;
    int format = 0;

    if (x.getWindowProperty(this->_display->get(), window, property, 0, PROPERTY_LIMIT, False, type, &actual, &format, &count, &left, &data) != Success) return values;
    if (data != nullptr) {
        // A format 32 property is given as longs
        const unsigned long* items = reinterpret_cast<const unsigned long*>(data);
        if (format == 32) values.assign(items, items + count);
        (void)x.free(data);
    }
    return values;
}

std::optional<x::desktop::WindowInfo> X11Windows::describe_(const Window window) const
{
    const x::desktop::X11Library& x = this->_display->x();
    XWindowAttributes attributes = {};
    XClassHint hint = {};
    x::desktop::WindowInfo info;
    Window child = 0;

    // Not mapped is not closed: the windows of the other workspaces and the minimized ones are listed too
    if (x.getWindowAttributes(this->_display->get(), window, &attributes) == 0) return std::nullopt;
    info.title = this->bytes_(window, this->_display->atom("_NET_WM_NAME"), this->_display->atom("UTF8_STRING"));
    if (info.title.empty()) info.title = this->bytes_(window, XA_WM_NAME, XA_STRING);
    if (info.title.empty()) return std::nullopt;

    const std::vector<unsigned long> pid = this->numbers_(window, this->_display->atom("_NET_WM_PID"), XA_CARDINAL);
    if (!pid.empty()) info.pid = static_cast<long long>(pid.front());
    const std::vector<unsigned long> desktop = this->numbers_(window, this->_display->atom("_NET_WM_DESKTOP"), XA_CARDINAL);
    if (!desktop.empty() && (desktop.front() & EVERY_DESKTOP) != EVERY_DESKTOP) info.workspace = static_cast<int>(desktop.front()) + 1;
    if (x.getClassHint(this->_display->get(), window, &hint) != 0) {
        if (hint.res_class != nullptr) info.app = hint.res_class;
        if (hint.res_class != nullptr) (void)x.free(hint.res_class);
        if (hint.res_name != nullptr) (void)x.free(hint.res_name);
    }
    (void)x.translateCoordinates(this->_display->get(), window, this->_display->root(), 0, 0, &info.frame.x, &info.frame.y, &child);
    info.frame.width = attributes.width;
    info.frame.height = attributes.height;
    info.id = static_cast<std::uint64_t>(window);
    return info;
}

bool X11Windows::exists_(const Window window) const
{
    XWindowAttributes attributes = {};

    return window != 0 && this->_display->x().getWindowAttributes(this->_display->get(), window, &attributes) != 0;
}

// Asked to the window manager, which decides
void X11Windows::send_(const Window window, const char* message, const long (&data)[5]) const
{
    XEvent event = {};

    event.xclient.type = ClientMessage;
    event.xclient.window = window;
    event.xclient.message_type = this->_display->atom(message);
    event.xclient.format = 32;
    std::memcpy(event.xclient.data.l, data, sizeof(data));
    (void)this->_display->x().sendEvent(this->_display->get(), this->_display->root(), False, SubstructureRedirectMask | SubstructureNotifyMask, &event);
}

std::vector<x::desktop::WindowInfo> X11Windows::list(void)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    std::vector<x::desktop::WindowInfo> windows;

    for (const unsigned long window: this->numbers_(this->_display->root(), this->_display->atom("_NET_CLIENT_LIST"), XA_WINDOW))
        if (std::optional<x::desktop::WindowInfo> info = this->describe_(static_cast<Window>(window))) windows.push_back(std::move(*info));
    return windows;
}

bool X11Windows::activate(const std::uint64_t id)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    const Window window = static_cast<Window>(id);

    if (!this->exists_(window)) return false;
    this->send_(window, "_NET_ACTIVE_WINDOW", {SOURCE_PAGER, CurrentTime, 0, 0, 0});
    (void)this->_display->x().mapRaised(this->_display->get(), window);
    (void)this->_display->x().flush(this->_display->get());
    return true;
}

bool X11Windows::place(const std::uint64_t id, const x::desktop::Rect& frame)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    const Window window = static_cast<Window>(id);
    // StaticGravity: x and y are the ones of list(), of the window without its borders; x, y, width, height given
    const long placement = StaticGravity | 0xF00 | (SOURCE_PAGER << 12);

    if (!this->exists_(window)) return false;
    this->send_(window, "_NET_WM_STATE", {STATE_REMOVE, static_cast<long>(this->_display->atom("_NET_WM_STATE_MAXIMIZED_HORZ")),
        static_cast<long>(this->_display->atom("_NET_WM_STATE_MAXIMIZED_VERT")), SOURCE_PAGER, 0});
    this->send_(window, "_NET_MOVERESIZE_WINDOW", {placement, frame.x, frame.y, frame.width, frame.height});
    (void)this->_display->x().flush(this->_display->get());
    return true;
}

bool X11Windows::close(const std::uint64_t id)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    const Window window = static_cast<Window>(id);

    if (!this->exists_(window)) return false;
    this->send_(window, "_NET_CLOSE_WINDOW", {CurrentTime, SOURCE_PAGER, 0, 0, 0});
    (void)this->_display->x().flush(this->_display->get());
    return true;
}

bool X11Windows::moveToWorkspace(const std::uint64_t id, const int workspace)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    const Window window = static_cast<Window>(id);

    if (workspace < 1 || !this->exists_(window)) return false;

    const std::vector<unsigned long> count = this->numbers_(this->_display->root(), this->_display->atom("_NET_NUMBER_OF_DESKTOPS"), XA_CARDINAL);
    if (count.empty() || static_cast<unsigned long>(workspace) > count.front()) return false;
    this->send_(window, "_NET_WM_DESKTOP", {workspace - 1, SOURCE_PAGER, 0, 0, 0});
    (void)this->_display->x().flush(this->_display->get());
    return true;
}

std::optional<std::uint64_t> X11Windows::focused(void)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    const std::vector<unsigned long> active = this->numbers_(this->_display->root(), this->_display->atom("_NET_ACTIVE_WINDOW"), XA_WINDOW);

    if (active.empty() || active.front() == 0) return std::nullopt;
    return static_cast<std::uint64_t>(active.front());
}

std::unique_ptr<x::desktop::IWindows> x::desktop::create_x11_windows(std::string& error)
{
    std::unique_ptr<x::desktop::X11Display> display = std::make_unique<x::desktop::X11Display>(error);

    if (!display->isOpen()) return nullptr;
    return std::make_unique<X11Windows>(std::move(display));
}
