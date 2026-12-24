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
##  @file hotkey.cpp

File Description:
##  A key combination taken from every application: X11 grab, or the portal on Wayland
\**************************************************************/

#define _Attribute
#define _Encapsulation
#define _Exception
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/portal.hpp"
#include "x/desktop/platform/linux/dbus.hpp"
#include "x/desktop/platform/linux/x11.hpp"
#include "x/desktop/input/hotkey.hpp"
#include "x/desktop/hidden/mark.hpp"
#include <X11/keysym.h>
#include <poll.h>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */
#define SHORTCUTS "org.freedesktop.portal.GlobalShortcuts"
#define POLL_STEP 100 // ms, to see that it is asked to stop
#define BIND_WAIT std::chrono::seconds(120) // the dialog of the portal

//----------------------------------------------------------------//
/* STRUCT */

// The calls of libX11 the grabs need and x11.hpp does not load
struct GrabLibrary {
    utils::encapsulation::SharedObject object{"libX11.so.6"};

    template<typename Fn>
    Fn load(const char* symbol) {return this->object.loadFunction<Fn>(symbol);};

    decltype(&::XGrabKey) grab = load<decltype(&::XGrabKey)>("XGrabKey");
    decltype(&::XUngrabKey) ungrab = load<decltype(&::XUngrabKey)>("XUngrabKey");
    decltype(&::XStringToKeysym) keysym = load<decltype(&::XStringToKeysym)>("XStringToKeysym");
    decltype(&::XkbSetDetectableAutoRepeat) detectableRepeat = load<decltype(&::XkbSetDetectableAutoRepeat)>("XkbSetDetectableAutoRepeat");
};

// What the thread of an X11 grab owns
struct Grab {
    std::unique_ptr<x::desktop::X11Display> display;
    std::unique_ptr<GrabLibrary> library;
    std::function<void(int)> pressed;
    x::desktop::PressCounter counter;
    unsigned int modifiers = 0;
    int keycode = 0;
    bool grabbed = false;

    ~Grab();
};

// What the thread of a portal shortcut owns, its session ends with the connection
struct Shortcut {
    std::unique_ptr<x::desktop::SessionBus> bus;
    std::function<void(int)> pressed;
    x::desktop::PressCounter counter;
    std::string session;
    std::string id;
};

// The errors of a grab, heard for the time of the call
struct GrabErrors {
    std::mutex lock; // the handler of Xlib is one for the whole process
    Display* display = nullptr;
    XErrorHandler previous = nullptr;
    bool refused = false;
};

//----------------------------------------------------------------//
/* TOOLS */

_cold static GrabErrors& grab_errors(void)
{
    static GrabErrors errors;

    return errors;
}

_cold static int hear_grab(Display* display, XErrorEvent* event)
{
    if (display == grab_errors().display) {
        grab_errors().refused = true;
        return 0;
    }
    return grab_errors().previous != nullptr ? grab_errors().previous(display, event) : 0;
}

// Caps lock and num lock change the state, a grab is asked for each case
_cold static void for_each_lock(const unsigned int modifiers, const std::function<void(unsigned int)>& action)
{
    for (const unsigned int lock: {0u, static_cast<unsigned int>(LockMask), static_cast<unsigned int>(Mod2Mask),
        static_cast<unsigned int>(LockMask | Mod2Mask)})
        action(modifiers | lock);
}

_cold static void call_back(const std::function<void(int)>& pressed, const int count)
{
    // An exception of the caller does not end the process from a thread of the library
    try {
        pressed(count);
    } catch (const std::exception& e) {
        return;
    }
}

_hot static void listen_grab(Grab& grab, const std::stop_token& stop)
{
    Display* display = grab.display->get();
    const x::desktop::X11Library& x = grab.display->x();
    bool down = false;

    while (!stop.stop_requested() && !grab.display->isBroken()) {
        struct pollfd wait = {ConnectionNumber(display), POLLIN, 0};
        if (x.pending(display) == 0) {
            (void)::poll(&wait, 1, POLL_STEP);
            if (x.pending(display) == 0) continue;
        }

        XEvent event = {};
        (void)x.nextEvent(display, &event);
        if (event.type == KeyRelease && static_cast<int>(event.xkey.keycode) == grab.keycode) down = false;
        if (event.type != KeyPress || static_cast<int>(event.xkey.keycode) != grab.keycode || down) continue;
        down = true; // held: not pressed again
        call_back(grab.pressed, grab.counter.press(std::chrono::steady_clock::now()));
    }
}

_hot static void listen_shortcut(Shortcut& shortcut, const std::stop_token& stop)
{
    while (!stop.stop_requested() && shortcut.bus->isConnected()) {
        const std::optional<x::desktop::BusMessage> message = shortcut.bus->next(std::chrono::milliseconds(POLL_STEP));

        if (!message || message->interface != SHORTCUTS || message->member != "Activated" || message->values.size() < 2) continue;
        if (message->values[0].text != shortcut.session || message->values[1].text != shortcut.id) continue;
        call_back(shortcut.pressed, shortcut.counter.press(std::chrono::steady_clock::now()));
    }
}

Grab::~Grab()
{
    if (!this->grabbed || this->display->isBroken()) return;
    for_each_lock(this->modifiers, [this](const unsigned int modifiers) {
        (void)this->library->ungrab(this->display->get(), this->keycode, modifiers, this->display->root());
    });
    (void)this->display->x().sync(this->display->get(), False);
}

_cold static std::unique_ptr<x::desktop::HotKey> grab_x11(const x::desktop::KeyCombination& combination, std::function<void(int)> pressed, std::string& error)
{
    std::shared_ptr<Grab> grab = std::make_shared<Grab>();

    grab->display = std::make_unique<x::desktop::X11Display>(error);
    if (!grab->display->isOpen()) return nullptr;
    try {
        grab->library = std::make_unique<GrabLibrary>();
    } catch (const utils::exception::IException& e) {
        error = "libX11 gives no key grab";
        return nullptr;
    }

    Display* display = grab->display->get();
    const x::desktop::X11Library& x = grab->display->x();
    const KeySym symbol = grab->library->keysym(combination.key.c_str());
    grab->keycode = symbol == NoSymbol ? 0 : x.keysymToKeycode(display, symbol);
    if (grab->keycode == 0) {
        error = "no key of this keyboard is " + combination.label;
        return nullptr;
    }
    grab->modifiers = (combination.ctrl ? ControlMask : 0u) | (combination.alt ? Mod1Mask : 0u)
        | (combination.shift ? ShiftMask : 0u) | (combination.super ? Mod4Mask : 0u);
    grab->pressed = std::move(pressed);
    (void)grab->library->detectableRepeat(display, True, nullptr);

    bool refused = false;
    {
        const std::scoped_lock guard(grab_errors().lock);
        (void)x.sync(display, False);
        grab_errors().display = display;
        grab_errors().refused = false;
        grab_errors().previous = x.setErrorHandler(hear_grab);
        for_each_lock(grab->modifiers, [&](const unsigned int modifiers) {
            (void)grab->library->grab(display, grab->keycode, modifiers, grab->display->root(), False, GrabModeAsync, GrabModeAsync);
        });
        (void)x.sync(display, False);
        (void)x.setErrorHandler(grab_errors().previous);
        grab_errors().display = nullptr;
        refused = grab_errors().refused;
    }
    grab->grabbed = true; // those accepted are given back
    if (refused) {
        error = x::desktop::combination_text(combination) + " is taken by another program";
        return nullptr;
    }

    std::jthread thread([grab](std::stop_token stop) {listen_grab(*grab, stop);});
    return std::make_unique<x::desktop::ThreadedHotKey>(x::desktop::combination_text(combination), std::move(thread));
}

_cold static std::unique_ptr<x::desktop::HotKey> bind_portal(const x::desktop::KeyCombination& combination, std::function<void(int)> pressed, std::string& error)
{
    std::shared_ptr<Shortcut> shortcut = std::make_shared<Shortcut>();

    shortcut->bus = x::desktop::connect_session_bus(error);
    if (!shortcut->bus) return nullptr;
    if (x::desktop::portal_version(*shortcut->bus, SHORTCUTS) == 0) {
        error = "this compositor gives no global shortcut (no GlobalShortcuts portal)";
        return nullptr;
    }

    const std::optional<x::desktop::BusValue> created = x::desktop::portal_request(*shortcut->bus, SHORTCUTS, "CreateSession", {},
        {{"session_handle_token", x::desktop::portal_token()}}, BIND_WAIT, error);
    if (!created) return nullptr;

    const x::desktop::BusValue* handle = x::desktop::bus_option(*created, "session_handle");
    if (handle == nullptr || handle->text.empty()) {
        error = "the portal opened no session";
        return nullptr;
    }
    shortcut->session = handle->text;

    // The same id each time: the portal remembers what the user chose
    shortcut->id = "libx-" + x::desktop::portal_trigger(combination);
    for (char& c: shortcut->id)
        if (c == '+' || c == '_') c = '-';

    const std::vector<x::desktop::BusShortcut> wanted = {{shortcut->id,
        {{"description", x::desktop::combination_text(combination)}, {"preferred_trigger", x::desktop::portal_trigger(combination)}}}};
    const std::string rule = "type='signal',interface='" SHORTCUTS "',member='Activated'";
    if (!shortcut->bus->call({"org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "AddMatch"}, {rule}, error)) return nullptr;

    const std::optional<x::desktop::BusValue> bound = x::desktop::portal_request(*shortcut->bus, SHORTCUTS, "BindShortcuts",
        {x::desktop::BusPath{shortcut->session}, wanted, std::string("")}, {}, BIND_WAIT, error);
    if (!bound) return nullptr;

    // What was accepted, and under which keys
    std::string kept;
    bool accepted = false;
    if (const x::desktop::BusValue* list = x::desktop::bus_option(*bound, "shortcuts")) {
        for (const x::desktop::BusValue& entry: list->items) {
            if (entry.items.size() < 2 || entry.items[0].text != shortcut->id) continue;
            accepted = true;
            if (const x::desktop::BusValue* trigger = x::desktop::bus_option(entry.items[1], "trigger_description")) kept = trigger->text;
        }
    }
    if (!accepted) {
        error = "the shortcut was not accepted";
        return nullptr;
    }
    shortcut->pressed = std::move(pressed);

    std::jthread thread([shortcut](std::stop_token stop) {listen_shortcut(*shortcut, stop);});
    return std::make_unique<x::desktop::ThreadedHotKey>(kept.empty() ? x::desktop::combination_text(combination) : kept, std::move(thread));
}

//----------------------------------------------------------------//
/* FUNCTION */

std::unique_ptr<x::desktop::HotKey> x::desktop::register_hotkey(std::string_view combination, std::function<void(int)> pressed, std::string& error,
    const x::desktop::Session& session)
{
    const std::optional<x::desktop::KeyCombination> keys = x::desktop::parse_combination(combination, error);

    if (!keys) return nullptr;
    if (!pressed) {
        error = "no function to call";
        return nullptr;
    }
    if (x::desktop::is_hidden_session(session)) {
        error = "a hidden desktop has no keyboard to take a combination from";
        return nullptr;
    }
    if (session.display == x::desktop::DisplayServer::X11) return grab_x11(*keys, std::move(pressed), error);
    if (session.display == x::desktop::DisplayServer::Wayland) return bind_portal(*keys, std::move(pressed), error);
    error = "no graphical session";
    return nullptr;
}
