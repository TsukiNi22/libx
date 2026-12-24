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
##  @file wayland.cpp

File Description:
##  Pointer and keyboard of a wlroots compositor, through its virtual devices
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/wayland.hpp"
#include "x/desktop/hidden/wayland.hpp"
#include "x/desktop/input/keymap.hpp"
#include "x/app/text.hpp"
#include <linux/input-event-codes.h>
#include <sys/socket.h>
#include <sys/mman.h>
#include <algorithm>
#include <sys/un.h>
#include <unistd.h>
#include <cstring>
#include <atomic>
#include <chrono>
#include <poll.h>
#include <mutex>
#include <set>

//----------------------------------------------------------------//
/* DEFINE */
#define DISPLAY_ID 1 // wl_display
#define SYNC 0 // wl_display requests
#define GET_REGISTRY 1
#define CREATE 0 // of both virtual device managers
#define KEYMAP 0 // zwp_virtual_keyboard_v1 requests
#define KEY 1
#define MODIFIERS 2
#define MOTION_ABSOLUTE 1 // zwlr_virtual_pointer_v1 requests
#define BUTTON 2
#define AXIS 3
#define FRAME 4
#define AXIS_SOURCE 5
#define AXIS_DISCRETE 7
#define XKB_V1 1 // keymap format

#define MASK_SHIFT 1u // the real modifiers of xkb
#define MASK_LOCK 2u
#define MASK_CONTROL 4u
#define MASK_ALT 8u
#define MASK_SUPER 64u
#define MASK_ALTGR 128u

#define NOTCH 120
#define NOTCH_UNITS 15 // of the surface coordinates, for one notch
#define CHUNK 240 // distinct characters of one keymap
#define ANSWER_WAIT 2000 // ms
#define FROZEN "frozen: input refused" // error() while frozen

//----------------------------------------------------------------//
/* CLASS */

class WaylandInjector final: public x::desktop::IInjector {
    private:
        mutable std::mutex _lock;
        const x::desktop::Size _screen;
        const std::chrono::steady_clock::time_point _started = std::chrono::steady_clock::now();
        std::vector<std::uint8_t> _received;
        std::set<int> _keys; // evdev codes held
        std::set<std::uint32_t> _buttons; // held
        std::string _error;
        std::atomic<bool> _frozen{false};
        std::uint32_t _next = 2; // id of the next object
        std::uint32_t _keyboard = 0;
        std::uint32_t _pointer = 0;
        std::uint32_t _locked = 0; // caps lock
        int _fd = -1;

        // ---------- Pre-Function -------- //
        bool send_(const x::desktop::WaylandMessage& message, const int file = -1);
        _nodiscard std::optional<x::desktop::WaylandEvent> event_(const int wait);
        void check_(const x::desktop::WaylandEvent& event);
        void drain_(void);
        bool keymap_(const std::string& keymap);
        void modifiers_(const bool held); // false: none, for a text
        void tap_(const std::uint32_t code, const bool down);
        void key_(const int evdev, const bool down);
        void button_(const std::uint32_t button, const bool down);
        void axis_(const std::uint32_t axis, const int delta);
        inline void frame_(void) {(void)this->send_(x::desktop::WaylandMessage(this->_pointer, FRAME));};
        void release_(void);
        _nodiscard inline std::uint32_t time_(void) const {return static_cast<std::uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - this->_started).count());};

    public:
        // ---------- Pre-Function -------- //
        void mouseMove(const int x, const int y) override;
        void mouseButton(const x::desktop::MouseButton button, const bool down) override;
        void mouseWheel(const int dx, const int dy) override;
        void key(std::string_view code, const bool down) override;
        void text(std::string_view text) override;
        void releaseAll(void) override;
        bool freeze(const bool frozen) override;
        _nodiscard std::string error(void) const override;
        _nodiscard bool start(const std::string& socket, std::string& error);

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "wayland";};

        // ---------- Constructor --------- //
        explicit WaylandInjector(const x::desktop::Size screen): _screen{screen} { /* Nothing */ };

        // ----------- Destructor --------- //
        ~WaylandInjector() override;
};

//----------------------------------------------------------------//
/* TOOLS */

_hot static std::uint32_t button_of(const x::desktop::MouseButton button)
{
    switch (button) {
        case x::desktop::MouseButton::Middle:  return BTN_MIDDLE;
        case x::desktop::MouseButton::Right:   return BTN_RIGHT;
        case x::desktop::MouseButton::Back:    return BTN_SIDE;
        case x::desktop::MouseButton::Forward: return BTN_EXTRA;
        default:                               return BTN_LEFT;
    }
}

_hot static std::uint32_t mask_of(const int evdev)
{
    switch (evdev) {
        case KEY_LEFTSHIFT:
        case KEY_RIGHTSHIFT: return MASK_SHIFT;
        case KEY_LEFTCTRL:
        case KEY_RIGHTCTRL:  return MASK_CONTROL;
        case KEY_LEFTALT:    return MASK_ALT;
        case KEY_RIGHTALT:   return MASK_ALTGR;
        case KEY_LEFTMETA:
        case KEY_RIGHTMETA:  return MASK_SUPER;
        default:             return 0;
    }
}

//----------------------------------------------------------------//
/* FUNCTION */

WaylandInjector::~WaylandInjector()
{
    this->releaseAll();
    if (this->_fd >= 0) (void)::close(this->_fd);
}

// The descriptor goes beside the bytes
bool WaylandInjector::send_(const x::desktop::WaylandMessage& message, const int file)
{
    std::vector<std::uint32_t> words = message.words();
    const std::size_t size = words.size() * sizeof(std::uint32_t);
    _alignas(struct cmsghdr) char control[CMSG_SPACE(sizeof(int))] = {};
    struct iovec part = {words.data(), size};
    struct msghdr header = {};

    if (this->_fd < 0) return false;
    header.msg_iov = &part;
    header.msg_iovlen = 1;
    if (file >= 0) {
        header.msg_control = control;
        header.msg_controllen = sizeof(control);
        struct cmsghdr* rights = CMSG_FIRSTHDR(&header);
        rights->cmsg_level = SOL_SOCKET;
        rights->cmsg_type = SCM_RIGHTS;
        rights->cmsg_len = CMSG_LEN(sizeof(int));
        std::memcpy(CMSG_DATA(rights), &file, sizeof(int));
    }
    if (::sendmsg(this->_fd, &header, MSG_NOSIGNAL) != static_cast<ssize_t>(size)) {
        // A message cut in two cannot be taken back: the connection is over
        this->_error = "the hidden desktop is gone";
        (void)::close(this->_fd);
        this->_fd = -1;
        return false;
    }
    return true;
}

std::optional<x::desktop::WaylandEvent> WaylandInjector::event_(const int wait)
{
    while (this->_fd >= 0) {
        if (const std::optional<x::desktop::WaylandEvent> event = x::desktop::take_event(this->_received)) return event;

        struct pollfd ready = {this->_fd, POLLIN, 0};
        if (::poll(&ready, 1, wait) <= 0) break;

        std::uint8_t buffer[4096];
        const ssize_t size = ::recv(this->_fd, buffer, sizeof(buffer), 0);
        if (size <= 0) {
            this->_error = "the hidden desktop is gone";
            (void)::close(this->_fd);
            this->_fd = -1;
            break;
        }
        this->_received.insert(this->_received.end(), buffer, buffer + size);
    }
    return std::nullopt;
}

// wl_display.error: object, code, message. The compositor closes the connection after it
void WaylandInjector::check_(const x::desktop::WaylandEvent& event)
{
    if (event.object != DISPLAY_ID || event.opcode != 0 || event.words.size() < 3) return;

    std::size_t at = 2;
    this->_error = "the compositor refused: " + x::desktop::wayland_string(event.words, at);
}

void WaylandInjector::drain_(void)
{
    while (const std::optional<x::desktop::WaylandEvent> event = this->event_(0))
        this->check_(*event);
}

bool WaylandInjector::keymap_(const std::string& keymap)
{
    const int file = ::memfd_create("libx-keymap", MFD_CLOEXEC);
    const std::size_t size = keymap.size() + 1; // with its ending 0
    bool sent = false;

    if (file < 0 || ::write(file, keymap.c_str(), size) != static_cast<ssize_t>(size)) {
        this->_error = "no memory for the keymap";
    } else {
        x::desktop::WaylandMessage message(this->_keyboard, KEYMAP);
        (void)message.add(XKB_V1).add(static_cast<std::uint32_t>(size));
        sent = this->send_(message, file);
    }
    if (file >= 0) (void)::close(file);
    return sent;
}

// The compositor does not follow the modifiers of a virtual keyboard: told each time they change
void WaylandInjector::modifiers_(const bool held)
{
    std::uint32_t depressed = 0;
    x::desktop::WaylandMessage message(this->_keyboard, MODIFIERS);

    if (held)
        for (const int evdev: this->_keys)
            depressed |= mask_of(evdev);
    (void)message.add(depressed).add(0).add(held ? this->_locked : 0).add(0);
    (void)this->send_(message);
}

void WaylandInjector::tap_(const std::uint32_t code, const bool down)
{
    x::desktop::WaylandMessage message(this->_keyboard, KEY);

    (void)message.add(this->time_()).add(code).add(down ? 1 : 0);
    (void)this->send_(message);
}

void WaylandInjector::key_(const int evdev, const bool down)
{
    this->tap_(static_cast<std::uint32_t>(evdev), down);
    if (down) this->_keys.insert(evdev);
    else this->_keys.erase(evdev);
    if (down && evdev == KEY_CAPSLOCK) this->_locked ^= MASK_LOCK;
    this->modifiers_(true);
}

void WaylandInjector::button_(const std::uint32_t button, const bool down)
{
    x::desktop::WaylandMessage message(this->_pointer, BUTTON);

    (void)message.add(this->time_()).add(button).add(down ? 1 : 0);
    (void)this->send_(message);
    this->frame_();
    if (down) this->_buttons.insert(button);
    else this->_buttons.erase(button);
}

// delta: 1/120 of a notch, positive goes down or right. The value is a 24.8 fixed
void WaylandInjector::axis_(const std::uint32_t axis, const int delta)
{
    const std::int32_t value = static_cast<std::int32_t>(static_cast<long long>(delta) * NOTCH_UNITS * 256 / NOTCH);
    const bool notches = delta / NOTCH != 0;
    x::desktop::WaylandMessage source(this->_pointer, AXIS_SOURCE);
    x::desktop::WaylandMessage message(this->_pointer, notches ? AXIS_DISCRETE : AXIS);

    (void)source.add(0); // a wheel
    (void)message.add(this->time_()).add(axis).add(static_cast<std::uint32_t>(value));
    if (notches) (void)message.add(static_cast<std::uint32_t>(delta / NOTCH));
    (void)this->send_(source);
    (void)this->send_(message);
    this->frame_();
}

void WaylandInjector::mouseMove(const int x, const int y)
{
    const std::scoped_lock guard(this->_lock);
    x::desktop::WaylandMessage message(this->_pointer, MOTION_ABSOLUTE);

    if (this->_frozen.load() || this->_screen.width <= 0 || this->_screen.height <= 0) return;
    (void)message.add(this->time_()).add(static_cast<std::uint32_t>(std::clamp(x, 0, this->_screen.width - 1)))
        .add(static_cast<std::uint32_t>(std::clamp(y, 0, this->_screen.height - 1)))
        .add(static_cast<std::uint32_t>(this->_screen.width)).add(static_cast<std::uint32_t>(this->_screen.height));
    (void)this->send_(message);
    this->frame_();
    this->drain_();
}

void WaylandInjector::mouseButton(const x::desktop::MouseButton button, const bool down)
{
    const std::scoped_lock guard(this->_lock);

    if (this->_frozen.load()) return;
    this->button_(button_of(button), down);
    this->drain_();
}

void WaylandInjector::mouseWheel(const int dx, const int dy)
{
    const std::scoped_lock guard(this->_lock);

    if (this->_frozen.load()) return;
    // +dy goes up and +dx left, the axes of Wayland count down and right
    if (dy != 0) this->axis_(0, -dy);
    if (dx != 0) this->axis_(1, -dx);
    this->drain_();
}

void WaylandInjector::key(std::string_view code, const bool down)
{
    const std::optional<x::desktop::KeyInfo> info = x::desktop::key_info(code);
    const std::scoped_lock guard(this->_lock);

    if (this->_frozen.load() || !info || info->evdev <= 0 || info->evdev >= KEY_MICMUTE) return;
    this->key_(info->evdev, down);
    this->drain_();
}

// A keymap made of the characters of the text, then the usual one back
void WaylandInjector::text(std::string_view text)
{
    std::u32string characters = x::app::to_utf32(text);
    const std::scoped_lock guard(this->_lock);

    for (std::size_t at = characters.find(U"\r\n"); at != std::u32string::npos; at = characters.find(U"\r\n", at))
        characters.erase(at, 1);

    std::size_t begin = 0;
    while (begin < characters.size() && !this->_frozen.load() && this->_fd >= 0) {
        std::u32string keys;
        std::size_t end = begin;
        for (; end < characters.size(); end++) {
            if (keys.find(characters[end]) != std::u32string::npos) continue;
            if (keys.size() >= CHUNK) break;
            keys.push_back(characters[end]);
        }
        if (!this->keymap_(x::desktop::character_keymap(keys))) break;
        this->modifiers_(false);
        for (std::size_t i = begin; i < end && !this->_frozen.load(); i++) {
            const std::uint32_t code = static_cast<std::uint32_t>(keys.find(characters[i]) + 1);
            this->tap_(code, true);
            this->tap_(code, false);
        }
        this->drain_();
        begin = end;
    }
    if (begin == 0) return;
    (void)this->keymap_(x::desktop::base_keymap());
    this->modifiers_(true);
    this->drain_();
}

void WaylandInjector::release_(void)
{
    const std::set<int> keys = this->_keys;
    const std::set<std::uint32_t> buttons = this->_buttons;

    for (const int evdev: keys)
        this->key_(evdev, false);
    for (const std::uint32_t button: buttons)
        this->button_(button, false);
}

void WaylandInjector::releaseAll(void)
{
    const std::scoped_lock guard(this->_lock);

    this->release_();
}

bool WaylandInjector::freeze(const bool frozen)
{
    this->_frozen.store(frozen); // first: a text being written stops on its own
    if (frozen) this->releaseAll();
    return true;
}

std::string WaylandInjector::error(void) const
{
    const std::scoped_lock guard(this->_lock);

    if (this->_frozen.load()) return FROZEN;
    return this->_error;
}

bool WaylandInjector::start(const std::string& socket, std::string& error)
{
    struct sockaddr_un address = {};
    const struct timeval patience = {ANSWER_WAIT / 1000, 0};

    address.sun_family = AF_UNIX;
    if (socket.size() >= sizeof(address.sun_path)) {
        error = "the path of the display is too long";
        return false;
    }
    std::memcpy(address.sun_path, socket.data(), socket.size());
    // xstyle: ignore-next 1 LU-SOCKET (the display passes file descriptors, libutils sockets cannot)
    this->_fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (this->_fd < 0 || ::connect(this->_fd, reinterpret_cast<const struct sockaddr*>(&address), sizeof(address)) != 0) {
        error = "no display at " + socket;
        return false;
    }
    (void)::setsockopt(this->_fd, SOL_SOCKET, SO_SNDTIMEO, &patience, sizeof(patience));

    const std::uint32_t registry = this->_next++;
    const std::uint32_t done = this->_next++;
    x::desktop::WaylandMessage list(DISPLAY_ID, GET_REGISTRY);
    x::desktop::WaylandMessage sync(DISPLAY_ID, SYNC);
    (void)list.add(registry);
    (void)sync.add(done);
    (void)this->send_(list);
    (void)this->send_(sync);

    // <name, interface> of what is needed, told before the answer to the sync
    std::uint32_t seat = 0;
    std::uint32_t keyboards = 0;
    std::uint32_t pointers = 0;
    bool answered = false;
    while (!answered) {
        const std::optional<x::desktop::WaylandEvent> event = this->event_(ANSWER_WAIT);
        if (!event) break;
        this->check_(*event);
        answered = event->object == done;
        if (event->object != registry || event->opcode != 0 || event->words.size() < 3) continue;
        std::size_t at = 1;
        const std::string interface = x::desktop::wayland_string(event->words, at);
        if (interface == "wl_seat" && seat == 0) seat = event->words[0];
        if (interface == "zwp_virtual_keyboard_manager_v1") keyboards = event->words[0];
        if (interface == "zwlr_virtual_pointer_manager_v1") pointers = event->words[0];
    }
    if (!answered || seat == 0 || keyboards == 0 || pointers == 0) {
        error = answered ? "this compositor has no virtual keyboard or pointer" : "the compositor does not answer";
        return false;
    }

    const std::function<std::uint32_t(std::uint32_t, const char*)> bind = [this, registry](const std::uint32_t name, const char* interface) {
        const std::uint32_t object = this->_next++;
        x::desktop::WaylandMessage message(registry, 0);
        (void)message.add(name).add(interface).add(1).add(object);
        (void)this->send_(message);
        return object;
    };
    const std::uint32_t seated = bind(seat, "wl_seat");
    const std::uint32_t keyboard_manager = bind(keyboards, "zwp_virtual_keyboard_manager_v1");
    const std::uint32_t pointer_manager = bind(pointers, "zwlr_virtual_pointer_manager_v1");

    this->_keyboard = this->_next++;
    this->_pointer = this->_next++;
    x::desktop::WaylandMessage keyboard(keyboard_manager, CREATE);
    x::desktop::WaylandMessage pointer(pointer_manager, CREATE);
    (void)keyboard.add(seated).add(this->_keyboard);
    (void)pointer.add(seated).add(this->_pointer);
    (void)this->send_(keyboard);
    (void)this->send_(pointer);
    (void)this->keymap_(x::desktop::base_keymap());
    this->drain_();
    if (this->_fd < 0 || !this->_error.empty()) {
        error = this->_error;
        return false;
    }
    return true;
}

std::unique_ptr<x::desktop::IInjector> x::desktop::create_wayland_injector(const std::string& socket, const x::desktop::Size screen, std::string& error)
{
    std::unique_ptr<WaylandInjector> injector = std::make_unique<WaylandInjector>(screen);

    error.clear();
    if (!injector->start(socket, error)) return nullptr;
    return injector;
}
