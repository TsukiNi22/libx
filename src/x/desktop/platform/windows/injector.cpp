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
##  Input of Windows through SendInput
\**************************************************************/

#define WIN32_LEAN_AND_MEAN
#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/windows/wide.hpp"
#include "x/desktop/input/IInjector.hpp"
#include "x/desktop/hidden/mark.hpp"
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <mutex>
#include <set>

//----------------------------------------------------------------//
/* DEFINE */

#define ABS_RANGE 65535
#define KEEP_KEYBOARD_STATE 0x4 // ToUnicodeEx: a dead key stays pending for the applications
#define FROZEN "frozen: input refused" // error() while frozen

//----------------------------------------------------------------//
/* CLASS */

class SendInputInjector final: public x::desktop::IInjector {
    private:
        mutable std::mutex _lock;
        const x::desktop::InjectorOptions _options;
        std::set<std::pair<WORD, DWORD>> _keys; // <code, flags> held
        std::set<x::desktop::MouseButton> _buttons;
        std::string _error;
        std::atomic<bool> _frozen{false};

        // ---------- Pre-Function -------- //
        void send_(INPUT input); // with the lock held
        void key_(const WORD virtualKey, const WORD scancode, const DWORD flags);
        void unit_(const wchar_t unit);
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
        _nodiscard std::string error(void) const override;
        _nodiscard std::string characterOf(std::string_view code, const bool shift, const bool altgr) const override;
        _nodiscard std::string codeOf(std::string_view character) const override;
        _nodiscard x::desktop::LockKeys lockKeys(void) const override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "sendinput";};

        // ---------- Constructor --------- //
        explicit SendInputInjector(const x::desktop::InjectorOptions& options): _options{options} { /* Nothing */ };

        // ----------- Destructor --------- //
        ~SendInputInjector() override;
};

//----------------------------------------------------------------//
/* TOOLS */

// The layout of the window that receives the keys
_cold static HKL active_layout(void)
{
    return ::GetKeyboardLayout(::GetWindowThreadProcessId(::GetForegroundWindow(), nullptr));
}

//----------------------------------------------------------------//
/* FUNCTION */

SendInputInjector::~SendInputInjector()
{
    this->releaseAll();
}

void SendInputInjector::send_(INPUT input) // xstyle: ignore CPP-SINGLE-STATEMENT (platform call, needs windows.h)
{
    if (::SendInput(1, &input, sizeof(input)) != 1) this->_error = "SendInput refused (a program with higher rights is in front)";
}

void SendInputInjector::key_(const WORD virtualKey, const WORD scancode, const DWORD flags)
{
    INPUT input = {};

    input.type = INPUT_KEYBOARD;
    input.ki.wVk = virtualKey;
    input.ki.wScan = scancode;
    input.ki.dwFlags = flags;
    this->send_(input);
}

// One UTF-16 unit, whatever the layout
void SendInputInjector::unit_(const wchar_t unit)
{
    this->key_(0, static_cast<WORD>(unit), KEYEVENTF_UNICODE);
    this->key_(0, static_cast<WORD>(unit), KEYEVENTF_UNICODE | KEYEVENTF_KEYUP);
}

void SendInputInjector::button_(const x::desktop::MouseButton button, const bool down)
{
    INPUT input = {};

    input.type = INPUT_MOUSE;
    switch (button) {
        case x::desktop::MouseButton::Left:   input.mi.dwFlags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP; break;
        case x::desktop::MouseButton::Middle: input.mi.dwFlags = down ? MOUSEEVENTF_MIDDLEDOWN : MOUSEEVENTF_MIDDLEUP; break;
        case x::desktop::MouseButton::Right:  input.mi.dwFlags = down ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_RIGHTUP; break;
        default:
            input.mi.dwFlags = down ? MOUSEEVENTF_XDOWN : MOUSEEVENTF_XUP;
            input.mi.mouseData = button == x::desktop::MouseButton::Back ? XBUTTON1 : XBUTTON2;
            break;
    }
    this->send_(input);
}

void SendInputInjector::mouseMove(const int x, const int y)
{
    const int width = this->_options.screen.width;
    const int height = this->_options.screen.height;
    std::lock_guard<std::mutex> lock(this->_lock);
    this->_error.clear(); // of this call: its first failure stays
    INPUT input = {};

    if (this->_frozen.load()) return;
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE;
    if (this->_options.area == x::desktop::PointerArea::Desktop) input.mi.dwFlags |= MOUSEEVENTF_VIRTUALDESK;
    if (width > 1) input.mi.dx = static_cast<LONG>(static_cast<long long>(std::clamp(x, 0, width - 1)) * ABS_RANGE / (width - 1));
    if (height > 1) input.mi.dy = static_cast<LONG>(static_cast<long long>(std::clamp(y, 0, height - 1)) * ABS_RANGE / (height - 1));
    this->send_(input);
}

void SendInputInjector::mouseButton(const x::desktop::MouseButton button, const bool down)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    this->_error.clear(); // of this call: its first failure stays

    if (this->_frozen.load()) return;
    this->button_(button, down);
    if (down) this->_buttons.insert(button);
    else this->_buttons.erase(button);
}

void SendInputInjector::mouseWheel(const int dx, const int dy)
{
    std::lock_guard<std::mutex> lock(this->_lock);
    this->_error.clear(); // of this call: its first failure stays
    INPUT input = {};

    if (this->_frozen.load()) return;
    input.type = INPUT_MOUSE;
    if (dy != 0) {
        input.mi.dwFlags = MOUSEEVENTF_WHEEL;
        input.mi.mouseData = static_cast<DWORD>(dy);
        this->send_(input);
    }
    // The horizontal wheel of Windows counts to the right
    if (dx != 0) {
        input.mi.dwFlags = MOUSEEVENTF_HWHEEL;
        input.mi.mouseData = static_cast<DWORD>(-dx);
        this->send_(input);
    }
}

void SendInputInjector::key(std::string_view code, const bool down)
{
    const std::optional<x::desktop::KeyInfo> info = x::desktop::key_info(code);
    std::lock_guard<std::mutex> lock(this->_lock);
    this->_error.clear(); // of this call: its first failure stays
    WORD virtualKey = 0;
    WORD scancode = 0;
    DWORD flags = 0;

    if (!info || this->_frozen.load()) return;
    // The scancode is the physical key, the virtual key only for the ones without
    if (info->scancode != 0) {
        scancode = info->scancode;
        flags = KEYEVENTF_SCANCODE | (info->extended ? KEYEVENTF_EXTENDEDKEY : 0u);
    } else if (info->virtualKey != 0) {
        virtualKey = info->virtualKey;
    } else {
        return;
    }
    this->key_(virtualKey, scancode, flags | (down ? 0u : KEYEVENTF_KEYUP));
    const WORD held = scancode != 0 ? scancode : virtualKey;
    if (down) this->_keys.insert({held, flags});
    else this->_keys.erase({held, flags});
}

void SendInputInjector::text(std::string_view text)
{
    const std::wstring units = x::desktop::to_wide(text);
    std::lock_guard<std::mutex> lock(this->_lock);
    this->_error.clear(); // of this call: its first failure stays

    for (std::size_t i = 0; i < units.size(); ++i) {
        if (this->_frozen.load()) return;
        if (units[i] == L'\r' && i + 1 < units.size() && units[i + 1] == L'\n') continue;
        if (units[i] == L'\n' || units[i] == L'\r' || units[i] == L'\t') {
            const WORD virtualKey = units[i] == L'\t' ? VK_TAB : VK_RETURN;
            this->key_(virtualKey, 0, 0);
            this->key_(virtualKey, 0, KEYEVENTF_KEYUP);
        } else {
            this->unit_(units[i]);
        }
    }
}

void SendInputInjector::releaseAll(void)
{
    std::lock_guard<std::mutex> lock(this->_lock);

    for (const auto &[code, flags]: this->_keys) {
        const bool scanned = (flags & KEYEVENTF_SCANCODE) != 0;
        this->key_(scanned ? 0 : code, scanned ? code : 0, flags | KEYEVENTF_KEYUP);
    }
    this->_keys.clear();
    for (const x::desktop::MouseButton button: this->_buttons)
        this->button_(button, false);
    this->_buttons.clear();
}

bool SendInputInjector::freeze(const bool frozen)
{
    this->_frozen.store(frozen); // first: a text being written stops on its own
    if (frozen) this->releaseAll(); // waits for the write under way
    return true;
}

std::string SendInputInjector::error(void) const
{
    std::lock_guard<std::mutex> lock(this->_lock);

    if (this->_frozen.load()) return FROZEN;
    return this->_error;
}

std::string SendInputInjector::characterOf(std::string_view code, const bool shift, const bool altgr) const
{
    const std::optional<x::desktop::KeyInfo> info = x::desktop::key_info(code);
    const HKL layout = active_layout();
    BYTE state[256] = {};
    wchar_t buffer[4] = {};

    if (!info || info->scancode == 0) return "";
    const UINT scancode = info->scancode | (info->extended ? 0xE000u : 0u);
    const UINT virtualKey = ::MapVirtualKeyExW(scancode, MAPVK_VSC_TO_VK_EX, layout);
    if (virtualKey == 0) return "";

    if (shift) state[VK_SHIFT] = 0x80;
    if (altgr) state[VK_CONTROL] = state[VK_MENU] = 0x80;
    if (::ToUnicodeEx(virtualKey, scancode, state, buffer, 4, KEEP_KEYBOARD_STATE, layout) != 1 || buffer[0] < 0x20) return "";
    return x::desktop::from_wide(std::wstring_view(buffer, 1));
}

std::string SendInputInjector::codeOf(std::string_view character) const
{
    std::wstring units = x::desktop::to_wide(character);
    const HKL layout = active_layout();

    if (units.size() != 1) return "";
    (void)::CharLowerBuffW(units.data(), 1);

    const SHORT found = ::VkKeyScanExW(units[0], layout);
    if (found == -1) return "";
    const UINT scancode = ::MapVirtualKeyExW(LOBYTE(found), MAPVK_VK_TO_VSC_EX, layout);
    return std::string(x::desktop::code_from_scancode(static_cast<std::uint16_t>(scancode & 0xFF), (scancode & 0xFF00) == 0xE000));
}

x::desktop::LockKeys SendInputInjector::lockKeys(void) const
{
    x::desktop::LockKeys keys;

    keys.caps = (::GetKeyState(VK_CAPITAL) & 1) != 0;
    keys.num = (::GetKeyState(VK_NUMLOCK) & 1) != 0;
    return keys;
}

std::unique_ptr<x::desktop::IInjector> x::desktop::create_injector(const x::desktop::InjectorOptions& options, std::string& error)
{
    error.clear();
    if (options.session.display != x::desktop::DisplayServer::Windows) {
        error = "no graphical session";
        return nullptr;
    }
    // SendInput goes to the desktop of the user, never to a hidden one
    if (x::desktop::is_hidden_session(options.session)) {
        error = "a hidden desktop: use HiddenDesktop::injector()";
        return nullptr;
    }
    return std::make_unique<SendInputInjector>(options);
}
