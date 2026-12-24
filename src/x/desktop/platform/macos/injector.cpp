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
##  @file injector.cpp

File Description:
##  Input of macOS through Quartz events
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/macos/text.hpp"
#include "x/desktop/input/IInjector.hpp"
#include "x/app/text.hpp"
#include <ApplicationServices/ApplicationServices.h>
#include <Carbon/Carbon.h>
#include <functional>
#include <algorithm>
#include <chrono>
#include <atomic>
#include <mutex>
#include <set>

//----------------------------------------------------------------//
/* DEFINE */

#define NOTCH 120
#define NOTCH_PIXELS 40
#define DOUBLE_CLICK std::chrono::milliseconds(400)
#define TEXT_UNITS 20 // of one keyboard event
#define MAC_TAB 0x30
#define MAC_ENTER 0x24
#define FROZEN "frozen: input refused" // error() while frozen

//----------------------------------------------------------------//
/* CLASS */

class QuartzInjector final: public x::desktop::IInjector {
    private:
        std::mutex _lock;
        const x::desktop::InjectorOptions _options;
        const CGEventSourceRef _source;
        std::set<int> _keys; // mac keycodes held
        std::set<x::desktop::MouseButton> _buttons;
        std::chrono::steady_clock::time_point _clicked;
        x::desktop::MouseButton _last = x::desktop::MouseButton::Left;
        CGPoint _position = {0, 0};
        long long _wheelX = 0; // pixels * NOTCH not sent yet
        long long _wheelY = 0;
        int _clicks = 1;
        std::atomic<bool> _frozen{false};

        // ---------- Pre-Function -------- //
        void post_(const CGEventRef event) const; // releases it
        _nodiscard CGEventFlags flags_(void) const;
        void key_(const int keycode, const bool down);
        void button_(const x::desktop::MouseButton button, const bool down);

    public:
        // ---------- Pre-Function -------- //
        void mouseMove(const int x, const int y) override;
        void mouseButton(const x::desktop::MouseButton button, const bool down) override;
        void mouseWheel(const int dx, const int dy) override;
        void key(std::string_view code, const bool down) override;
        void text(std::string_view text) override;
        void releaseAll(void) override;
        bool freeze(const bool frozen) override;
        _nodiscard std::string characterOf(std::string_view code, const bool shift, const bool altgr) const override;
        _nodiscard std::string codeOf(std::string_view character) const override;
        _nodiscard x::desktop::LockKeys lockKeys(void) const override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override  {return "cgevent";};
        _nodiscard std::string error(void) const override {return this->_frozen.load() ? FROZEN : "";};

        // ---------- Constructor --------- //
        explicit QuartzInjector(const x::desktop::InjectorOptions& options)
        : _options{options}, _source{::CGEventSourceCreate(kCGEventSourceStateHIDSystemState)} { /* Nothing */ };

        // ----------- Destructor --------- //
        ~QuartzInjector() override;
};

//----------------------------------------------------------------//
/* TOOLS */

// The points covered by the coordinates of the application
_cold static CGRect covered_area(const x::desktop::PointerArea area)
{
    CGRect bounds = ::CGDisplayBounds(::CGMainDisplayID());
    CGDirectDisplayID displays[16];
    std::uint32_t count = 0;

    if (area == x::desktop::PointerArea::Primary || ::CGGetActiveDisplayList(16, displays, &count) != kCGErrorSuccess) return bounds;
    for (std::uint32_t i = 0; i < count; ++i)
        bounds = ::CGRectUnion(bounds, ::CGDisplayBounds(displays[i]));
    return bounds;
}

_cold static std::string unicode_of(const int keycode, const bool shift, const bool altgr)
{
    const TISInputSourceRef source = ::TISCopyCurrentKeyboardLayoutInputSource();
    std::string text;

    if (source == nullptr) return text;
    const CFDataRef data = static_cast<CFDataRef>(::TISGetInputSourceProperty(source, kTISPropertyUnicodeKeyLayoutData));
    if (data != nullptr) {
        const UCKeyboardLayout* layout = reinterpret_cast<const UCKeyboardLayout*>(::CFDataGetBytePtr(data));
        const UInt32 modifiers = ((shift ? shiftKey : 0) | (altgr ? optionKey : 0)) >> 8;
        UniChar characters[4];
        UniCharCount length = 0;
        UInt32 dead = 0;
        if (::UCKeyTranslate(layout, static_cast<UInt16>(keycode), kUCKeyActionDisplay, modifiers, ::LMGetKbdType(),
            kUCKeyTranslateNoDeadKeysBit, &dead, 4, &length, characters) == noErr && length == 1 && characters[0] >= 0x20)
            x::app::encode_utf8(static_cast<char32_t>(characters[0]), text);
    }
    ::CFRelease(source);
    return text;
}

//----------------------------------------------------------------//
/* FUNCTION */

QuartzInjector::~QuartzInjector()
{
    this->releaseAll();
    if (this->_source != nullptr) ::CFRelease(this->_source);
}

void QuartzInjector::post_(const CGEventRef event) const
{
    if (event == nullptr) return;
    ::CGEventPost(kCGHIDEventTap, event);
    ::CFRelease(event);
}

CGEventFlags QuartzInjector::flags_(void) const
{
    CGEventFlags flags = 0;

    for (const int keycode: this->_keys) {
        if (keycode == 0x38 || keycode == 0x3C) flags |= kCGEventFlagMaskShift;
        if (keycode == 0x3B || keycode == 0x3E) flags |= kCGEventFlagMaskControl;
        if (keycode == 0x3A || keycode == 0x3D) flags |= kCGEventFlagMaskAlternate;
        if (keycode == 0x37 || keycode == 0x36) flags |= kCGEventFlagMaskCommand;
    }
    return flags;
}

void QuartzInjector::key_(const int keycode, const bool down)
{
    const CGEventRef event = ::CGEventCreateKeyboardEvent(this->_source, static_cast<CGKeyCode>(keycode), down);

    if (down) this->_keys.insert(keycode);
    else this->_keys.erase(keycode);
    if (event != nullptr) ::CGEventSetFlags(event, this->flags_());
    this->post_(event);
}

void QuartzInjector::button_(const x::desktop::MouseButton button, const bool down)
{
    CGEventType type = down ? kCGEventOtherMouseDown : kCGEventOtherMouseUp;
    CGMouseButton number = static_cast<CGMouseButton>(button == x::desktop::MouseButton::Back ? 3 : button == x::desktop::MouseButton::Forward ? 4 : 2);

    if (button == x::desktop::MouseButton::Left) {
        type = down ? kCGEventLeftMouseDown : kCGEventLeftMouseUp;
        number = kCGMouseButtonLeft;
    } else if (button == x::desktop::MouseButton::Right) {
        type = down ? kCGEventRightMouseDown : kCGEventRightMouseUp;
        number = kCGMouseButtonRight;
    }

    const CGEventRef event = ::CGEventCreateMouseEvent(this->_source, type, this->_position, number);
    if (event != nullptr) {
        ::CGEventSetIntegerValueField(event, kCGMouseEventClickState, this->_clicks);
        ::CGEventSetFlags(event, this->flags_());
    }
    this->post_(event);
}

void QuartzInjector::mouseMove(const int x, const int y)
{
    const CGRect area = covered_area(this->_options.area);
    std::lock_guard<std::mutex> lock(this->_lock);
    CGEventType type = kCGEventMouseMoved;
    CGMouseButton number = kCGMouseButtonLeft;

    if (this->_frozen.load()) return;
    this->_position.x = area.origin.x + (this->_options.screen.width > 0 ? x * area.size.width / this->_options.screen.width : x);
    this->_position.y = area.origin.y + (this->_options.screen.height > 0 ? y * area.size.height / this->_options.screen.height : y);
    // A move with a button held is a drag
    if (this->_buttons.contains(x::desktop::MouseButton::Left)) {
        type = kCGEventLeftMouseDragged;
    } else if (this->_buttons.contains(x::desktop::MouseButton::Right)) {
        type = kCGEventRightMouseDragged;
        number = kCGMouseButtonRight;
    } else if (!this->_buttons.empty()) {
        type = kCGEventOtherMouseDragged;
        number = kCGMouseButtonCenter;
    }
    this->post_(::CGEventCreateMouseEvent(this->_source, type, this->_position, number));
}

void QuartzInjector::mouseButton(const x::desktop::MouseButton button, const bool down)
{
    std::lock_guard<std::mutex> lock(this->_lock);

    if (this->_frozen.load()) return;
    if (down) {
        const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
        this->_clicks = button == this->_last && now - this->_clicked < DOUBLE_CLICK ? this->_clicks + 1 : 1;
        this->_clicked = now;
        this->_last = button;
        this->_buttons.insert(button);
    } else {
        this->_buttons.erase(button);
    }
    this->button_(button, down);
}

void QuartzInjector::mouseWheel(const int dx, const int dy)
{
    std::lock_guard<std::mutex> lock(this->_lock);

    if (this->_frozen.load()) return;
    this->_wheelX += static_cast<long long>(dx) * NOTCH_PIXELS;
    this->_wheelY += static_cast<long long>(dy) * NOTCH_PIXELS;
    const std::int32_t horizontal = static_cast<std::int32_t>(this->_wheelX / NOTCH);
    const std::int32_t vertical = static_cast<std::int32_t>(this->_wheelY / NOTCH);
    if (horizontal == 0 && vertical == 0) return;
    this->_wheelX %= NOTCH;
    this->_wheelY %= NOTCH;
    this->post_(::CGEventCreateScrollWheelEvent(this->_source, kCGScrollEventUnitPixel, 2, vertical, horizontal));
}

void QuartzInjector::key(std::string_view code, const bool down)
{
    const std::optional<x::desktop::KeyInfo> info = x::desktop::key_info(code);
    std::lock_guard<std::mutex> lock(this->_lock);

    if (info && info->mac >= 0 && !this->_frozen.load()) this->key_(info->mac, down);
}

void QuartzInjector::text(std::string_view text)
{
    const std::u32string characters = x::app::to_utf32(text);
    std::lock_guard<std::mutex> lock(this->_lock);
    std::u16string units;
    const std::function<void(void)> flush = [this, &units](void) {
        for (const bool down: {true, false}) {
            if (units.empty()) return;
            const CGEventRef event = ::CGEventCreateKeyboardEvent(this->_source, 0, down);
            if (event != nullptr) ::CGEventKeyboardSetUnicodeString(event, units.size(), reinterpret_cast<const UniChar*>(units.data()));
            this->post_(event);
        }
        units.clear();
    };

    for (std::size_t i = 0; i < characters.size(); ++i) {
        const char32_t character = characters[i];
        if (this->_frozen.load()) break;
        if (character == U'\r' && i + 1 < characters.size() && characters[i + 1] == U'\n') continue;
        if (character == U'\n' || character == U'\r' || character == U'\t') {
            const int keycode = character == U'\t' ? MAC_TAB : MAC_ENTER;
            (void)flush();
            this->key_(keycode, true);
            this->key_(keycode, false);
            continue;
        }
        // A surrogate pair stays in one event
        if (units.size() + (character > 0xFFFF ? 2 : 1) > TEXT_UNITS) flush();
        if (character > 0xFFFF) {
            units.push_back(static_cast<char16_t>(0xD800 + ((character - 0x10000) >> 10)));
            units.push_back(static_cast<char16_t>(0xDC00 + ((character - 0x10000) & 0x3FF)));
        } else {
            units.push_back(static_cast<char16_t>(character));
        }
    }
    (void)flush();
}

void QuartzInjector::releaseAll(void)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    const std::set<int> keys = this->_keys;
    const std::set<x::desktop::MouseButton> buttons = this->_buttons;

    for (const int keycode: keys)
        this->key_(keycode, false);
    this->_buttons.clear();
    for (const x::desktop::MouseButton button: buttons)
        this->button_(button, false);
}

bool QuartzInjector::freeze(const bool frozen)
{
    this->_frozen.store(frozen); // first: a text being written stops on its own
    if (frozen) this->releaseAll(); // waits for the write under way
    return true;
}

std::string QuartzInjector::characterOf(std::string_view code, const bool shift, const bool altgr) const
{
    const std::optional<x::desktop::KeyInfo> info = x::desktop::key_info(code);

    if (!info || info->mac < 0) return "";
    return unicode_of(info->mac, shift, altgr);
}

std::string QuartzInjector::codeOf(std::string_view character) const
{
    std::u32string wanted = x::app::to_utf32(character);

    if (wanted.size() != 1) return "";
    if (wanted[0] >= U'A' && wanted[0] <= U'Z') wanted[0] += 0x20;

    const std::string lower = x::app::to_utf8(wanted);
    for (int keycode = 0; keycode < 0x80; ++keycode)
        if (unicode_of(keycode, false, false) == lower) return std::string(x::desktop::code_from_mac(keycode));
    return "";
}

x::desktop::LockKeys QuartzInjector::lockKeys(void) const
{
    x::desktop::LockKeys keys;

    keys.caps = (::CGEventSourceFlagsState(kCGEventSourceStateHIDSystemState) & kCGEventFlagMaskAlphaShift) != 0;
    return keys;
}

std::unique_ptr<x::desktop::IInjector> x::desktop::create_injector(const x::desktop::InjectorOptions& options, std::string& error)
{
    const void* keys[] = {kAXTrustedCheckOptionPrompt};
    const void* values[] = {kCFBooleanTrue};

    error.clear();
    if (options.session.display != x::desktop::DisplayServer::Quartz) {
        error = "no graphical session";
        return nullptr;
    }

    // Asks the user once, the events are dropped without the permission
    const CFDictionaryRef prompt = ::CFDictionaryCreate(nullptr, keys, values, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    const bool trusted = ::AXIsProcessTrustedWithOptions(prompt);
    ::CFRelease(prompt);
    if (!trusted) {
        error = "allow the application in System Settings > Privacy & Security > Accessibility";
        return nullptr;
    }
    return std::make_unique<QuartzInjector>(options);
}
