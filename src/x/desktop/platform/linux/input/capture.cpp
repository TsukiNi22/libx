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
##  @file capture.cpp

File Description:
##  Keys of an X11 session (XInput 2 raw events)
\**************************************************************/

#define _Attribute
#define _Exception
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/x11.hpp"
#include "x/desktop/input/ICapture.hpp"
#include "x/desktop/input/keymap.hpp"
#include "x/app/text.hpp"
#include <X11/keysym.h>
#include <poll.h>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */

#define KEYCODE_OFFSET 8 // an X keycode is the evdev code + 8

/* XInput 2: values of its protocol, its headers are often absent */
#define XI_ALL_MASTERS 1
#define XI_RAW_KEY_PRESS 13
#define XI_MAJOR 2
#define XI_MINOR 2 // raw events also while another client grabs the keyboard

//----------------------------------------------------------------//
/* STRUCT */

struct XiEventMask {
    int deviceid;
    int length;
    unsigned char* mask;
};

// The start of XIRawEvent: nothing after it is read
struct XiRawKey {
    int type;
    unsigned long serial;
    Bool sent;
    Display* display;
    int extension;
    int evtype;
    Time time;
    int deviceid;
    int sourceid;
    int detail; // the keycode
};

struct XiLibrary {
    utils::encapsulation::SharedObject object{"libXi.so.6"};

    template<typename Fn>
    Fn load(const char* symbol) {return this->object.loadFunction<Fn>(symbol);};

    int (*queryVersion)(Display*, int*, int*) = load<int (*)(Display*, int*, int*)>("XIQueryVersion");
    int (*selectEvents)(Display*, Window, XiEventMask*, int) = load<int (*)(Display*, Window, XiEventMask*, int)>("XISelectEvents");
};

// Characters of the keysyms, a plain mapping is used without it
struct XkbText {
    utils::encapsulation::SharedObject object{"libxkbcommon.so.0"};
    std::uint32_t (*toUtf32)(std::uint32_t) = object.loadFunction<std::uint32_t (*)(std::uint32_t)>("xkb_keysym_to_utf32");
};

//----------------------------------------------------------------//
/* CLASS */

class X11Capture final: public x::desktop::ICapture {
    private:
        mutable std::mutex _lock; // Xlib without XInitThreads
        const std::unique_ptr<x::desktop::X11Display> _display;
        const std::unique_ptr<XiLibrary> _xi;
        const std::unique_ptr<XkbText> _text; // nullptr without libxkbcommon
        const int _opcode; // of the XInput extension

        // ---------- Pre-Function -------- //
        _nodiscard std::optional<x::desktop::CapturedKey> pending_(void); // the next key already received
        _nodiscard x::desktop::CapturedKey describe_(const int keycode) const;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::optional<x::desktop::CapturedKey> next(const std::chrono::milliseconds timeout) override;
        _nodiscard std::string error(void) const override;

        // ---------- Constructor --------- //
        X11Capture(std::unique_ptr<x::desktop::X11Display> display, std::unique_ptr<XiLibrary> xi, std::unique_ptr<XkbText> text, const int opcode)
        : _display{std::move(display)}, _xi{std::move(xi)}, _text{std::move(text)}, _opcode{opcode} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::CapturedKey X11Capture::describe_(const int keycode) const
{
    const x::desktop::X11Library& x = this->_display->x();
    x::desktop::CapturedKey key;
    XkbStateRec state = {};
    unsigned int consumed = 0;
    KeySym symbol = NoSymbol;
    char32_t character = 0;

    (void)x.keyboardState(this->_display->get(), XkbUseCoreKbd, &state);
    key.code = std::string(x::desktop::code_from_evdev(keycode - KEYCODE_OFFSET));
    key.ctrl = (state.mods & ControlMask) != 0;
    key.alt = (state.mods & Mod1Mask) != 0;
    key.shift = (state.mods & ShiftMask) != 0;
    key.meta = (state.mods & Mod4Mask) != 0;
    if (!x.lookupKeySym(this->_display->get(), static_cast<KeyCode>(keycode), XkbBuildCoreState(state.mods, state.group), &consumed, &symbol)) return key;

    if (this->_text) character = static_cast<char32_t>(this->_text->toUtf32(static_cast<std::uint32_t>(symbol)));
    else if ((symbol >= XK_space && symbol <= XK_asciitilde) || (symbol >= XK_nobreakspace && symbol <= XK_ydiaeresis)) character = static_cast<char32_t>(symbol);
    else if ((symbol & 0xff000000) == 0x01000000) character = static_cast<char32_t>(symbol & 0x00ffffff);
    if (character >= 0x20 && character != 0x7F) key.text = x::app::to_utf8(std::u32string(1, character));
    return key;
}

std::optional<x::desktop::CapturedKey> X11Capture::pending_(void)
{
    const x::desktop::X11Library& x = this->_display->x();
    XEvent event = {};

    while (!this->_display->isBroken() && x.pending(this->_display->get()) > 0) {
        (void)x.nextEvent(this->_display->get(), &event);
        if (event.type == MappingNotify) (void)x.refreshMapping(&event.xmapping); // the layout changed
        if (event.type != GenericEvent || event.xcookie.extension != this->_opcode || !x.getEventData(this->_display->get(), &event.xcookie)) continue;
        const bool pressed = event.xcookie.evtype == XI_RAW_KEY_PRESS;
        const int keycode = pressed ? static_cast<const XiRawKey*>(event.xcookie.data)->detail : 0;
        x.freeEventData(this->_display->get(), &event.xcookie);
        if (pressed) return this->describe_(keycode);
    }
    return std::nullopt;
}

std::optional<x::desktop::CapturedKey> X11Capture::next(const std::chrono::milliseconds timeout)
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;
    std::lock_guard<std::mutex> lock(this->_lock);

    while (true) {
        if (std::optional<x::desktop::CapturedKey> key = this->pending_()) return key;
        const std::chrono::milliseconds left = std::chrono::duration_cast<std::chrono::milliseconds>(end - std::chrono::steady_clock::now());
        if (left.count() <= 0) return std::nullopt;
        // A server gone: nothing to read, the time still passes for a caller looping on us
        pollfd ready = {this->_display->isBroken() ? -1 : ConnectionNumber(this->_display->get()), POLLIN, 0};
        (void)::poll(&ready, 1, static_cast<int>(left.count()));
    }
}

std::string X11Capture::error(void) const
{
    std::lock_guard<std::mutex> lock(this->_lock);

    return this->_display->isBroken() ? "the X server is gone" : "";
}

std::unique_ptr<x::desktop::ICapture> x::desktop::create_capture(std::string& error, const x::desktop::Session& session)
{
    error.clear();
    // Xwayland would only give the keys typed in its own windows
    if (session.display != x::desktop::DisplayServer::X11) {
        error = session.display == x::desktop::DisplayServer::Wayland ? "Wayland gives no application the keys of the others" : "no graphical session";
        return nullptr;
    }

    std::unique_ptr<x::desktop::X11Display> display = std::make_unique<x::desktop::X11Display>(error);
    std::unique_ptr<XiLibrary> xi;
    std::unique_ptr<XkbText> text;
    int opcode = 0;
    int event = 0;
    int failure = 0;
    int major = XI_MAJOR;
    int minor = XI_MINOR;

    if (!display->isOpen()) return nullptr;
    try {
        xi = std::make_unique<XiLibrary>();
    } catch (const utils::exception::IException& e) {
        error = "libXi is not installed";
        return nullptr;
    }
    try {
        text = std::make_unique<XkbText>();
    } catch (const utils::exception::IException& e) {
        text = nullptr;
    }
    if (!display->x().queryExtension(display->get(), "XInputExtension", &opcode, &event, &failure) || xi->queryVersion(display->get(), &major, &minor) != Success) {
        error = "XInput 2 extension missing";
        return nullptr;
    }

    unsigned char bits[(XI_RAW_KEY_PRESS >> 3) + 1] = {};
    bits[XI_RAW_KEY_PRESS >> 3] |= 1 << (XI_RAW_KEY_PRESS & 7);
    XiEventMask mask = {XI_ALL_MASTERS, static_cast<int>(sizeof(bits)), bits};
    if (xi->selectEvents(display->get(), display->root(), &mask, 1) != Success) {
        error = "XInput 2 refuses the raw keys";
        return nullptr;
    }
    (void)display->x().flush(display->get());
    return std::make_unique<X11Capture>(std::move(display), std::move(xi), std::move(text), opcode);
}
