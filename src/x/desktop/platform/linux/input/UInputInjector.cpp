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
##  @file UInputInjector.cpp

File Description:
##  Virtual pointer and keyboard of the kernel (/dev/uinput)
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/input/backends.hpp"
#include "x/desktop/input/plan.hpp"
#include <condition_variable>
#include <linux/uinput.h>
#include <system_error>
#include <sys/ioctl.h>
#include <algorithm>
#include <unistd.h>
#include <fcntl.h>
#include <utility>
#include <cstring>
#include <atomic>
#include <cerrno>
#include <thread>
#include <deque>
#include <mutex>
#include <set>

//----------------------------------------------------------------//
/* DEFINE */

#define ABS_RANGE 32767
#define NOTCH 120
#define VENDOR_ID 0x1d6b
#define POINTER_ID 0x0101
#define KEYBOARD_ID 0x0102
#define FROZEN "frozen: input refused" // error() while frozen

//----------------------------------------------------------------//
/* STRUCT */

// Events written together
struct Batch {
    int fd = -1;
    std::vector<struct input_event> events;
    bool paced = false; // a character of a text: one per slot
};

//----------------------------------------------------------------//
/* CLASS */

class UInputInjector final: public x::desktop::IInjector {
    private:
        mutable std::mutex _lock;
        std::condition_variable_any _wake;
        std::deque<Batch> _queue; // waiting behind a text
        std::set<std::pair<int, int>> _held; // <fd, code> pressed
        const x::desktop::InjectorOptions _options;
        const x::desktop::Layout _layout;
        std::string _error;
        std::size_t _dropped = 0; // characters of the last text with no key
        std::atomic<bool> _frozen{false};
        int _pointer = -1;
        int _keyboard = -1;
        int _x = 0; // last position, in device units
        int _y = 0;
        int _wheelX = 0; // part of a notch not told yet
        int _wheelY = 0;
        std::jthread _writer; // last: stopped before what it uses dies

        // ---------- Pre-Function -------- //
        void write_(const Batch& batch); // with the lock held
        void emit_(Batch batch); // now, or behind the pending text
        void run_(std::stop_token stoken);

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

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override                                                             {return "uinput";};
        _nodiscard std::string characterOf(std::string_view code, const bool shift, const bool altgr) const override {return this->_layout.textOf(code, shift, altgr);};
        _nodiscard std::string codeOf(std::string_view character) const override                                     {return std::string(this->_layout.codeOf(character));};
        _nodiscard x::desktop::LockKeys lockKeys(void) const override                                                {return x::desktop::read_lock_keys();};

        // ---------- Constructor --------- //
        UInputInjector(const x::desktop::InjectorOptions& options, x::desktop::Layout layout, const int pointer, const int keyboard);

        // ----------- Destructor --------- //
        ~UInputInjector() override;
};

//----------------------------------------------------------------//
/* TOOLS */

_cold static std::string reason(void)
{
    return std::error_code(errno, std::generic_category()).message();
}

_hot static struct input_event event_of(const int type, const int code, const int value)
{
    struct input_event event = {};

    event.type = static_cast<std::uint16_t>(type);
    event.code = static_cast<std::uint16_t>(code);
    event.value = value;
    return event;
}

_hot static void add_report(std::vector<struct input_event>& events)
{
    events.push_back(event_of(EV_SYN, SYN_REPORT, 0));
}

_hot static int button_code(const x::desktop::MouseButton button)
{
    switch (button) {
        case x::desktop::MouseButton::Middle:  return BTN_MIDDLE;
        case x::desktop::MouseButton::Right:   return BTN_RIGHT;
        case x::desktop::MouseButton::Back:    return BTN_SIDE;
        case x::desktop::MouseButton::Forward: return BTN_EXTRA;
        default:                               return BTN_LEFT;
    }
}

_cold static void setup_pointer(const int fd)
{
    (void)::ioctl(fd, UI_SET_EVBIT, EV_KEY);
    for (const int button: {BTN_LEFT, BTN_RIGHT, BTN_MIDDLE, BTN_SIDE, BTN_EXTRA})
        (void)::ioctl(fd, UI_SET_KEYBIT, button);
    (void)::ioctl(fd, UI_SET_EVBIT, EV_REL);
    for (const int axis: {REL_WHEEL, REL_HWHEEL, REL_WHEEL_HI_RES, REL_HWHEEL_HI_RES})
        (void)::ioctl(fd, UI_SET_RELBIT, axis);
    (void)::ioctl(fd, UI_SET_EVBIT, EV_ABS);
    for (const int axis: {ABS_X, ABS_Y}) {
        struct uinput_abs_setup setup = {};
        setup.code = static_cast<std::uint16_t>(axis);
        setup.absinfo.maximum = ABS_RANGE;
        setup.absinfo.resolution = 1;
        (void)::ioctl(fd, UI_SET_ABSBIT, axis);
        (void)::ioctl(fd, UI_ABS_SETUP, &setup);
    }
    (void)::ioctl(fd, UI_SET_PROPBIT, INPUT_PROP_POINTER);
}

_cold static void setup_keyboard(const int fd)
{
    (void)::ioctl(fd, UI_SET_EVBIT, EV_KEY);
    (void)::ioctl(fd, UI_SET_EVBIT, EV_REP);
    for (int key = KEY_ESC; key < KEY_MICMUTE; ++key)
        (void)::ioctl(fd, UI_SET_KEYBIT, key);
}

// The created device, -1 and the reason
_cold static int create_device(const std::string& name, const std::uint16_t product, std::string& error)
{
    struct uinput_setup setup = {};
    int fd = ::open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);

    if (fd < 0) {
        const int first = errno;
        fd = ::open("/dev/input/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0 && errno == ENOENT) errno = first; // the reason of the usual path
    }
    if (fd < 0) {
        error = "/dev/uinput not writable (" + reason() + ")";
        return -1;
    }

    if (product == POINTER_ID) setup_pointer(fd);
    else setup_keyboard(fd);
    setup.id.bustype = BUS_VIRTUAL;
    setup.id.vendor = VENDOR_ID;
    setup.id.product = product;
    setup.id.version = 1;
    std::memcpy(setup.name, name.data(), std::min(name.size(), sizeof(setup.name) - 1));
    if (::ioctl(fd, UI_DEV_SETUP, &setup) != 0 || ::ioctl(fd, UI_DEV_CREATE) != 0) {
        error = "the virtual device " + name + " cannot be created (" + reason() + ")";
        (void)::close(fd);
        return -1;
    }
    return fd;
}

_cold static void destroy_device(const int fd)
{
    if (fd < 0) return;
    (void)::ioctl(fd, UI_DEV_DESTROY);
    (void)::close(fd);
}

//----------------------------------------------------------------//
/* FUNCTION */

UInputInjector::UInputInjector(const x::desktop::InjectorOptions& options, x::desktop::Layout layout, const int pointer, const int keyboard)
: _options{options}, _layout{std::move(layout)}, _pointer{pointer}, _keyboard{keyboard}
{
    this->_writer = std::jthread([this](std::stop_token stoken) {this->run_(stoken);});
}

UInputInjector::~UInputInjector()
{
    (void)this->_writer.request_stop();
    this->_writer.join();
    this->releaseAll();
    destroy_device(this->_pointer);
    destroy_device(this->_keyboard);
}

void UInputInjector::write_(const Batch& batch)
{
    const std::size_t size = batch.events.size() * sizeof(struct input_event);

    if (::write(batch.fd, batch.events.data(), size) != static_cast<ssize_t>(size)) {
        this->_error = "write to the virtual device: " + reason();
        return;
    }
    // Held keys follow what is written: a queued release may be dropped
    for (const struct input_event& event: batch.events) {
        if (event.type != EV_KEY) continue;
        if (event.value != 0) this->_held.insert({batch.fd, event.code});
        else this->_held.erase({batch.fd, event.code});
    }
}

void UInputInjector::emit_(Batch batch)
{
    std::lock_guard<std::mutex> lock(this->_lock);

    if (this->_frozen.load()) return;
    if (this->_queue.empty() && !batch.paced) {
        this->write_(batch);
        return;
    }
    this->_queue.push_back(std::move(batch));
    this->_wake.notify_one();
}

void UInputInjector::run_(std::stop_token stoken)
{
    while (!stoken.stop_requested()) {
        std::unique_lock<std::mutex> lock(this->_lock);
        if (!this->_wake.wait(lock, stoken, [this](void) {return !this->_queue.empty();})) break;

        const Batch batch = std::move(this->_queue.front());
        this->_queue.pop_front();
        this->write_(batch);
        lock.unlock();
        if (batch.paced) std::this_thread::sleep_for(this->_options.pace);
    }
}

void UInputInjector::mouseMove(const int x, const int y)
{
    const int width = this->_options.screen.width;
    const int height = this->_options.screen.height;
    Batch batch = {this->_pointer, {}, false};
    int deviceX = 0;
    int deviceY = 0;

    if (width > 1) deviceX = static_cast<int>(static_cast<long long>(std::clamp(x, 0, width - 1)) * ABS_RANGE / (width - 1));
    if (height > 1) deviceY = static_cast<int>(static_cast<long long>(std::clamp(y, 0, height - 1)) * ABS_RANGE / (height - 1));
    batch.events = {event_of(EV_ABS, ABS_X, deviceX), event_of(EV_ABS, ABS_Y, deviceY), event_of(EV_SYN, SYN_REPORT, 0)};

    std::lock_guard<std::mutex> lock(this->_lock);
    this->_error.clear(); // of this call: its first failure stays
    if (this->_frozen.load()) return;
    this->_x = deviceX;
    this->_y = deviceY;
    this->write_(batch); // never behind a text: the order of the keys does not depend on it
}

void UInputInjector::mouseButton(const x::desktop::MouseButton button, const bool down)
{
    Batch batch = {this->_pointer, {}, false};

    {
        std::lock_guard<std::mutex> lock(this->_lock);
        this->_error.clear(); // of this call: its first failure stays
        // Behind a text: the click goes where the pointer was when asked
        if (!this->_queue.empty()) {
            batch.events = {event_of(EV_ABS, ABS_X, this->_x), event_of(EV_ABS, ABS_Y, this->_y)};
            add_report(batch.events);
        }
    }
    batch.events.push_back(event_of(EV_KEY, button_code(button), down ? 1 : 0));
    add_report(batch.events);
    this->emit_(std::move(batch));
}

void UInputInjector::mouseWheel(const int dx, const int dy)
{
    Batch batch = {this->_pointer, {}, false};

    {
        std::lock_guard<std::mutex> lock(this->_lock);
        this->_error.clear(); // of this call: its first failure stays
        if (dy != 0) {
            this->_wheelY += dy;
            batch.events.push_back(event_of(EV_REL, REL_WHEEL_HI_RES, dy));
            if (this->_wheelY / NOTCH != 0) batch.events.push_back(event_of(EV_REL, REL_WHEEL, this->_wheelY / NOTCH));
            this->_wheelY %= NOTCH;
        }
        // The horizontal wheel of the kernel counts to the right
        if (dx != 0) {
            this->_wheelX -= dx;
            batch.events.push_back(event_of(EV_REL, REL_HWHEEL_HI_RES, -dx));
            if (this->_wheelX / NOTCH != 0) batch.events.push_back(event_of(EV_REL, REL_HWHEEL, this->_wheelX / NOTCH));
            this->_wheelX %= NOTCH;
        }
    }
    if (batch.events.empty()) return;
    add_report(batch.events);
    this->emit_(std::move(batch));
}

void UInputInjector::key(std::string_view code, const bool down)
{
    const std::optional<x::desktop::KeyInfo> info = x::desktop::key_info(code);
    Batch batch = {this->_keyboard, {}, false};

    {
        std::lock_guard<std::mutex> lock(this->_lock);
        this->_error.clear(); // of this call: its first failure stays
    }
    if (!info || info->evdev <= 0 || info->evdev >= KEY_MICMUTE) return;
    batch.events.push_back(event_of(EV_KEY, info->evdev, down ? 1 : 0));
    add_report(batch.events);
    this->emit_(std::move(batch));
}

void UInputInjector::text(std::string_view text)
{
    std::size_t dropped = 0;
    const std::vector<x::desktop::KeyTap> taps = x::desktop::plan_text(this->_layout, text, &dropped);

    {
        std::lock_guard<std::mutex> lock(this->_lock);
        this->_error.clear(); // of this call: its first failure stays
        this->_dropped = dropped;
    }
    for (const x::desktop::KeyTap& tap: taps) {
        if (this->_frozen.load()) return;
        Batch batch = {this->_keyboard, {}, true};
        for (const x::desktop::KeyStep& step: tap) {
            batch.events.push_back(event_of(EV_KEY, step.evdev, step.down ? 1 : 0));
            add_report(batch.events);
        }
        this->emit_(std::move(batch));
    }
}

void UInputInjector::releaseAll(void)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    const std::set<std::pair<int, int>> held = this->_held;

    this->_queue.clear();
    for (const auto &[fd, code]: held)
        this->write_({fd, {event_of(EV_KEY, code, 0), event_of(EV_SYN, SYN_REPORT, 0)}, false});
}

bool UInputInjector::freeze(const bool frozen)
{
    this->_frozen.store(frozen); // first: a text being written stops on its own
    if (frozen) this->releaseAll(); // waits for the write under way
    return true;
}

std::string UInputInjector::error(void) const
{
    std::lock_guard<std::mutex> lock(this->_lock);

    if (this->_frozen.load()) return FROZEN;
    if (this->_error.empty() && this->_dropped != 0)
        return std::to_string(this->_dropped) + " character(s) of the text cannot be typed with this keyboard layout";
    return this->_error;
}

std::unique_ptr<x::desktop::IInjector> x::desktop::create_uinput_injector(const x::desktop::InjectorOptions& options, std::string& error)
{
    const int pointer = create_device(options.name + " virtual pointer", POINTER_ID, error);

    if (pointer < 0) {
        if (!options.hint.empty()) error += ": " + options.hint;
        return nullptr;
    }

    const int keyboard = create_device(options.name + " virtual keyboard", KEYBOARD_ID, error);
    if (keyboard < 0) {
        destroy_device(pointer);
        return nullptr;
    }
    return std::make_unique<UInputInjector>(options, x::desktop::load_session_layout(options.session), pointer, keyboard);
}
