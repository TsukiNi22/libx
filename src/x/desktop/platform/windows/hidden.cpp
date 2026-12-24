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
##  @file hidden.cpp

File Description:
##  A desktop of its own (CreateDesktop) in a job, driven by window messages
\**************************************************************/

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
    #define NOMINMAX
#endif
#define _Attribute
#include <utils/utils.hpp>
#include "x/app/platform/windows/command_line.hpp"
#include "x/desktop/platform/windows/worker.hpp"
#include "x/desktop/platform/windows/wide.hpp"
#include "x/desktop/hidden/HiddenDesktop.hpp"
#include "x/desktop/screen/camera.hpp"
#include "x/desktop/hidden/mark.hpp"
#include "x/app/doctor/Doctor.hpp"
#include "x/app/process/list.hpp"
#include <filesystem>
#include <windows.h>
#include <algorithm>
#include <cstdlib>
#include <atomic>
#include <format>
#include <set>

//----------------------------------------------------------------//
/* DEFINE */

#define RENDER_FULL 2 // PrintWindow: PW_RENDERFULLCONTENT
#define SCANCODE_TO_KEY 3 // MapVirtualKey: MAPVK_VSC_TO_VK_EX
#define LONGEST_SIDE 16384 // of a desktop or a window
#define HIT_WAIT 500 // ms a window has to say what is under the pointer
#define QUEUE_TRIES 200 // of 10 ms, when the queue of a window is full
#define LISTED_PROCESSES 1024
#define FROZEN "frozen: input refused" // error() while frozen
#define NO_COMBINATION "a key combination cannot be sent to a hidden desktop"
#define NO_DRAG "the frame of a window cannot be used in a hidden desktop: use windows()"

//----------------------------------------------------------------//
/* STRUCT */

// The desktop and the thread that sits on it: every call about its windows goes through run()
struct Desk {
    HDESK handle = nullptr;
    std::unique_ptr<x::desktop::Worker> worker;

    ~Desk();
};

struct x::desktop::HiddenDesktop::Impl {
    std::shared_ptr<Desk> desk;
    std::function<std::vector<x::desktop::Rect>(void)> masks;
    std::string name;
    x::desktop::Size size;
    HANDLE job = nullptr; // its closing kills every program of the desktop

    ~Impl();
};

// Messages of one mouse button
struct ButtonMessages {
    UINT down;
    UINT up;
    UINT twice;
    WPARAM held; // MK_*
    WORD extra; // XBUTTON*
};

//----------------------------------------------------------------//
/* CLASS */

class HiddenCamera final: public x::desktop::ICamera {
    private:
        std::shared_ptr<Desk> _desk;
        x::desktop::Size _size;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::Monitor> monitors(void) override;
        _nodiscard std::optional<x::desktop::Image> capture(const x::desktop::Rect& area, std::string& error) override;
        _nodiscard std::optional<x::desktop::Rect> frameOf(const std::uint64_t id, std::string& error) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "win32";};

        // ---------- Constructor --------- //
        explicit HiddenCamera(std::shared_ptr<Desk> desk, const x::desktop::Size size): _desk{std::move(desk)}, _size{size} { /* Nothing */ };
};

/*
 * Window messages only, SendInput would reach the desktop of the user
 * The private members and the state are used on the thread of the desktop only
*/
class MessageInjector final: public x::desktop::IInjector {
    private:
        std::shared_ptr<Desk> _desk;
        const x::desktop::Size _size;
        std::set<x::desktop::MouseButton> _buttons;
        std::set<std::pair<WORD, LPARAM>> _keys; // <virtual key, lParam of its press> held
        std::set<WORD> _modifiers;
        POINT _pointer = {0, 0};
        POINT _lastPoint = {0, 0}; // of the last press, for a double click
        HWND _pressed = nullptr; // what gets the mouse while a button is held
        HWND _lastWindow = nullptr;
        DWORD _lastTime = 0;
        std::string _error;
        std::atomic<bool> _frozen{false};

        // ---------- Pre-Function -------- //
        void post_(const HWND window, const UINT message, const WPARAM first, const LPARAM second);
        _nodiscard WPARAM mouse_state_(void) const;
        void button_(const x::desktop::MouseButton button, const bool down);
        void release_(void);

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
        _nodiscard std::string name(void) const override {return "messages";};

        // ---------- Constructor --------- //
        explicit MessageInjector(std::shared_ptr<Desk> desk, const x::desktop::Size size): _desk{std::move(desk)}, _size{size} { /* Nothing */ };

        // ----------- Destructor --------- //
        ~MessageInjector() override;
};

// The window list of the system, asked from the thread of the desktop
class DeskWindows final: public x::desktop::IWindows {
    private:
        std::shared_ptr<Desk> _desk;
        std::unique_ptr<x::desktop::IWindows> _windows;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::WindowInfo> list(void) override;
        _nodiscard std::optional<x::desktop::WindowInfo> info(const std::uint64_t id) override;
        bool activate(const std::uint64_t id) override;
        bool place(const std::uint64_t id, const x::desktop::Rect& frame) override;
        bool close(const std::uint64_t id) override;
        _nodiscard std::optional<std::uint64_t> focused(void) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "win32";};

        // ---------- Constructor --------- //
        explicit DeskWindows(std::shared_ptr<Desk> desk, std::unique_ptr<x::desktop::IWindows> windows):
            _desk{std::move(desk)}, _windows{std::move(windows)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* TOOLS */

_hot static HWND handle_of(const std::uint64_t id)
{
    return reinterpret_cast<HWND>(static_cast<std::uintptr_t>(id));
}

static BOOL CALLBACK add_shown(const HWND window, const LPARAM data)
{
    if (::IsWindowVisible(window) && !::IsIconic(window)) reinterpret_cast<std::vector<HWND>*>(data)->push_back(window);
    return TRUE;
}

// The windows of the desktop of this thread, the one in front first
_cold static std::vector<HWND> shown_windows(void)
{
    std::vector<HWND> windows;

    (void)::EnumWindows(&add_shown, reinterpret_cast<LPARAM>(&windows));
    return windows;
}

// Where the keys go: the focus of the window in front, nullptr: no window
_cold static HWND keyboard_window(void)
{
    const std::vector<HWND> windows = shown_windows();
    GUITHREADINFO info = {};

    if (windows.empty()) return nullptr;
    info.cbSize = sizeof(info);
    if (::GetGUIThreadInfo(::GetWindowThreadProcessId(windows.front(), nullptr), &info) && info.hwndFocus != nullptr) return info.hwndFocus;
    return windows.front();
}

_cold static LRESULT hit_test(const HWND window, const POINT point)
{
    DWORD_PTR hit = HTNOWHERE;

    if (::SendMessageTimeoutW(window, WM_NCHITTEST, 0, MAKELPARAM(point.x, point.y), SMTO_ABORTIFHUNG, HIT_WAIT, &hit) == 0) return HTNOWHERE;
    return static_cast<LRESULT>(hit);
}

_hot static LPARAM client_point(const HWND window, const POINT point)
{
    POINT client = point;

    (void)::ScreenToClient(window, &client);
    return MAKELPARAM(client.x, client.y);
}

_cold static ButtonMessages messages_of(const x::desktop::MouseButton button)
{
    switch (button) {
        case x::desktop::MouseButton::Left:    return {WM_LBUTTONDOWN, WM_LBUTTONUP, WM_LBUTTONDBLCLK, MK_LBUTTON, 0};
        case x::desktop::MouseButton::Middle:  return {WM_MBUTTONDOWN, WM_MBUTTONUP, WM_MBUTTONDBLCLK, MK_MBUTTON, 0};
        case x::desktop::MouseButton::Right:   return {WM_RBUTTONDOWN, WM_RBUTTONUP, WM_RBUTTONDBLCLK, MK_RBUTTON, 0};
        case x::desktop::MouseButton::Back:    return {WM_XBUTTONDOWN, WM_XBUTTONUP, WM_XBUTTONDBLCLK, MK_XBUTTON1, XBUTTON1};
        default:                               return {WM_XBUTTONDOWN, WM_XBUTTONUP, WM_XBUTTONDBLCLK, MK_XBUTTON2, XBUTTON2};
    }
}

_cold static bool is_modifier(const WORD key)
{
    return (key >= VK_LSHIFT && key <= VK_RMENU) || key == VK_SHIFT || key == VK_CONTROL || key == VK_MENU || key == VK_LWIN || key == VK_RWIN;
}

// The window as it draws itself, even behind others
_hot static std::optional<x::desktop::Image> window_picture(const HWND window, const int width, const int height)
{
    BITMAPINFO info = {};
    void* pixels = nullptr;

    if (width <= 0 || height <= 0 || width > LONGEST_SIDE || height > LONGEST_SIDE || ::IsHungAppWindow(window)) return std::nullopt;
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height; // lines from the top
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;

    const HDC memory = ::CreateCompatibleDC(nullptr);
    const HBITMAP bitmap = memory != nullptr ? ::CreateDIBSection(memory, &info, DIB_RGB_COLORS, &pixels, nullptr, 0) : nullptr;
    std::optional<x::desktop::Image> image;

    if (bitmap != nullptr) {
        const HGDIOBJ previous = ::SelectObject(memory, bitmap);
        if (::PrintWindow(window, memory, RENDER_FULL)) {
            (void)::GdiFlush();
            const std::uint8_t* bgra = static_cast<const std::uint8_t*>(pixels);
            image = x::desktop::black_image(width, height);
            for (std::size_t i = 0; i < image->rgba.size(); i += 4) {
                image->rgba[i] = bgra[i + 2];
                image->rgba[i + 1] = bgra[i + 1];
                image->rgba[i + 2] = bgra[i];
            }
        }
        (void)::SelectObject(memory, previous);
        (void)::DeleteObject(bitmap);
    }
    if (memory != nullptr) (void)::DeleteDC(memory);
    return image;
}

//----------------------------------------------------------------//
/* FUNCTION */

/* desktop */
Desk::~Desk()
{
    this->worker.reset(); // a desktop with a thread on it is not closed
    if (this->handle != nullptr) (void)::CloseDesktop(this->handle);
}

x::desktop::HiddenDesktop::Impl::~Impl()
{
    if (this->job != nullptr) (void)::CloseHandle(this->job);
}

/* camera */
std::vector<x::desktop::Monitor> HiddenCamera::monitors(void)
{
    return {{"hidden", {0, 0, this->_size.width, this->_size.height}, 1.0, true}};
}

std::optional<x::desktop::Image> HiddenCamera::capture(const x::desktop::Rect& area, std::string& error)
{
    x::desktop::Image canvas = x::desktop::black_image(area.width, area.height);

    if (canvas.empty()) {
        error = "no such area";
        return std::nullopt;
    }
    this->_desk->worker->run([&canvas, &area](void) {
        const std::vector<HWND> windows = shown_windows();
        // The last one first, the one in front painted over the others
        for (auto window = windows.rbegin(); window != windows.rend(); ++window) {
            RECT rect = {};
            if (!::GetWindowRect(*window, &rect)) continue;
            const x::desktop::Rect where = {rect.left - area.x, rect.top - area.y, rect.right - rect.left, rect.bottom - rect.top};
            if (x::desktop::intersection(where, {0, 0, area.width, area.height}).width <= 0) continue;
            if (const std::optional<x::desktop::Image> picture = window_picture(*window, where.width, where.height))
                x::desktop::paste_image(canvas, *picture, where);
        }
    });
    return canvas;
}

std::optional<x::desktop::Rect> HiddenCamera::frameOf(const std::uint64_t id, std::string& error)
{
    std::optional<x::desktop::Rect> frame;

    this->_desk->worker->run([&frame, id](void) {
        RECT rect = {};
        if (::IsWindow(handle_of(id)) && !::IsIconic(handle_of(id)) && ::GetWindowRect(handle_of(id), &rect))
            frame = x::desktop::Rect{rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top};
    });
    if (!frame) error = "no such window";
    return frame;
}

/* injector */
MessageInjector::~MessageInjector()
{
    this->releaseAll();
}

void MessageInjector::post_(const HWND window, const UINT message, const WPARAM first, const LPARAM second)
{
    for (int tries = 0; tries < QUEUE_TRIES; tries++) {
        if (::PostMessageW(window, message, first, second)) return;
        if (::GetLastError() != ERROR_NOT_ENOUGH_QUOTA) break;
        ::Sleep(10);
    }
    this->_error = "the window refused the input";
}

WPARAM MessageInjector::mouse_state_(void) const
{
    WPARAM state = 0;

    for (const x::desktop::MouseButton button: this->_buttons)
        state |= messages_of(button).held;
    for (const WORD key: this->_modifiers) {
        if (key == VK_SHIFT || key == VK_LSHIFT || key == VK_RSHIFT) state |= MK_SHIFT;
        if (key == VK_CONTROL || key == VK_LCONTROL || key == VK_RCONTROL) state |= MK_CONTROL;
    }
    return state;
}

void MessageInjector::button_(const x::desktop::MouseButton button, const bool down)
{
    const ButtonMessages messages = messages_of(button);
    HWND window = this->_pressed != nullptr ? this->_pressed : ::WindowFromPoint(this->_pointer);

    this->_error.clear();
    if (!down) {
        const bool held = this->_buttons.erase(button) != 0;
        if (held && window != nullptr) this->post_(window, messages.up, MAKEWPARAM(this->mouse_state_(), messages.extra), client_point(window, this->_pointer));
        if (this->_buttons.empty()) this->_pressed = nullptr;
        return;
    }
    if (window == nullptr) return;

    LRESULT hit = hit_test(window, this->_pointer);
    while (hit == HTTRANSPARENT && ::GetParent(window) != nullptr) {
        window = ::GetParent(window);
        hit = hit_test(window, this->_pointer);
    }

    const HWND root = ::GetAncestor(window, GA_ROOT);
    (void)::SetWindowPos(root, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS);

    // The frame of a window starts a loop of the system reading the real mouse: its three buttons are asked apart
    if (hit != HTCLIENT && this->_pressed == nullptr) {
        const bool left = button == x::desktop::MouseButton::Left;
        if (left && hit == HTCLOSE) this->post_(root, WM_CLOSE, 0, 0);
        else if (left && hit == HTMINBUTTON) this->post_(root, WM_SYSCOMMAND, SC_MINIMIZE, 0);
        else if (left && hit == HTMAXBUTTON) this->post_(root, WM_SYSCOMMAND, ::IsZoomed(root) ? SC_RESTORE : SC_MAXIMIZE, 0);
        else this->_error = NO_DRAG;
        return;
    }

    // A double click is made by the system from the real mouse: said here to the windows that take it
    const DWORD now = ::GetTickCount();
    const bool twice = window == this->_lastWindow && now - this->_lastTime <= ::GetDoubleClickTime()
        && std::abs(this->_pointer.x - this->_lastPoint.x) <= ::GetSystemMetrics(SM_CXDOUBLECLK) / 2
        && std::abs(this->_pointer.y - this->_lastPoint.y) <= ::GetSystemMetrics(SM_CYDOUBLECLK) / 2
        && (::GetClassLongPtrW(window, GCL_STYLE) & CS_DBLCLKS) != 0;

    this->_buttons.insert(button);
    this->_pressed = window;
    this->_lastWindow = twice ? nullptr : window;
    this->_lastTime = now;
    this->_lastPoint = this->_pointer;
    this->post_(window, twice ? messages.twice : messages.down, MAKEWPARAM(this->mouse_state_(), messages.extra), client_point(window, this->_pointer));
}

void MessageInjector::release_(void)
{
    const std::set<x::desktop::MouseButton> buttons = this->_buttons;
    const HWND window = this->_keys.empty() ? nullptr : keyboard_window();

    for (const x::desktop::MouseButton button: buttons)
        this->button_(button, false);
    for (const auto &[key, data]: this->_keys)
        if (window != nullptr) this->post_(window, WM_KEYUP, key, data | static_cast<LPARAM>(0xC0000000u));
    this->_keys.clear();
    this->_modifiers.clear();
}

void MessageInjector::mouseMove(const int x, const int y)
{
    this->_desk->worker->run([this, x, y](void) {
        if (this->_frozen.load()) return;
        this->_pointer = {std::clamp(x, 0, this->_size.width - 1), std::clamp(y, 0, this->_size.height - 1)};

        const HWND window = this->_pressed != nullptr ? this->_pressed : ::WindowFromPoint(this->_pointer);
        this->_error.clear();
        if (window != nullptr) this->post_(window, WM_MOUSEMOVE, this->mouse_state_(), client_point(window, this->_pointer));
    });
}

void MessageInjector::mouseButton(const x::desktop::MouseButton button, const bool down)
{
    this->_desk->worker->run([this, button, down](void) {
        if (!this->_frozen.load()) this->button_(button, down);
    });
}

void MessageInjector::mouseWheel(const int dx, const int dy)
{
    this->_desk->worker->run([this, dx, dy](void) {
        const HWND window = ::WindowFromPoint(this->_pointer);
        const LPARAM where = MAKELPARAM(this->_pointer.x, this->_pointer.y); // of the screen, unlike the others

        if (this->_frozen.load() || window == nullptr) return;
        this->_error.clear();
        if (dy != 0) this->post_(window, WM_MOUSEWHEEL, MAKEWPARAM(this->mouse_state_(), dy), where);
        // The horizontal wheel of Windows counts to the right
        if (dx != 0) this->post_(window, WM_MOUSEHWHEEL, MAKEWPARAM(this->mouse_state_(), -dx), where);
    });
}

void MessageInjector::key(std::string_view code, const bool down)
{
    const std::optional<x::desktop::KeyInfo> info = x::desktop::key_info(code);

    if (!info) return;
    this->_desk->worker->run([this, &info, down](void) {
        const UINT scancode = info->scancode | (info->extended ? 0xE000u : 0u);
        const WORD key = info->scancode != 0 ? static_cast<WORD>(::MapVirtualKeyW(scancode, SCANCODE_TO_KEY)) : info->virtualKey;

        if (this->_frozen.load() || key == 0) return;
        this->_error.clear();
        // Posted keys leave the state of the keyboard as it is: the program would not see the modifier
        if (is_modifier(key)) {
            if (down) this->_modifiers.insert(key);
            else this->_modifiers.erase(key);
            return;
        }
        if (down && !this->_modifiers.empty()) {
            this->_error = NO_COMBINATION;
            return;
        }

        const HWND window = keyboard_window();
        const LPARAM data = static_cast<LPARAM>(1u | ((info->scancode & 0xFFu) << 16) | (info->extended ? 1u << 24 : 0u));
        if (window == nullptr) {
            this->_error = "no window in the hidden desktop";
            return;
        }
        if (down) this->_keys.insert({key, data});
        else if (this->_keys.erase({key, data}) == 0) return;
        this->post_(window, down ? WM_KEYDOWN : WM_KEYUP, key, down ? data : data | static_cast<LPARAM>(0xC0000000u));
    });
}

void MessageInjector::text(std::string_view text)
{
    const std::wstring units = x::desktop::to_wide(text);

    this->_desk->worker->run([this, &units](void) {
        const HWND window = keyboard_window();

        if (this->_frozen.load()) return;
        this->_error.clear();
        if (window == nullptr) {
            this->_error = "no window in the hidden desktop";
            return;
        }
        for (std::size_t i = 0; i < units.size() && !this->_frozen.load(); ++i) {
            if (units[i] == L'\r' && i + 1 < units.size() && units[i + 1] == L'\n') continue;
            this->post_(window, WM_CHAR, units[i] == L'\n' ? L'\r' : units[i], 1);
        }
    });
}

void MessageInjector::releaseAll(void)
{
    this->_desk->worker->run([this](void) {this->release_();});
}

bool MessageInjector::freeze(const bool frozen)
{
    this->_frozen.store(frozen); // first: a text being written stops on its own
    if (frozen) this->releaseAll(); // waits for the write under way
    return true;
}

std::string MessageInjector::error(void) const
{
    std::string error;

    if (this->_frozen.load()) return FROZEN;
    this->_desk->worker->run([this, &error](void) {error = this->_error;});
    return error;
}

/* windows */
std::vector<x::desktop::WindowInfo> DeskWindows::list(void)
{
    std::vector<x::desktop::WindowInfo> windows;

    this->_desk->worker->run([this, &windows](void) {windows = this->_windows->list();});
    return windows;
}

std::optional<x::desktop::WindowInfo> DeskWindows::info(const std::uint64_t id)
{
    std::optional<x::desktop::WindowInfo> info;

    this->_desk->worker->run([this, &info, id](void) {info = this->_windows->info(id);});
    return info;
}

// A desktop nobody sees has no foreground: in front of the others is what counts
bool DeskWindows::activate(const std::uint64_t id)
{
    bool done = false;

    this->_desk->worker->run([&done, id](void) {
        const HWND window = handle_of(id);
        if (!::IsWindow(window)) return;
        if (::IsIconic(window)) (void)::ShowWindowAsync(window, SW_RESTORE);
        done = ::SetWindowPos(window, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS) != 0;
    });
    return done;
}

bool DeskWindows::place(const std::uint64_t id, const x::desktop::Rect& frame)
{
    bool done = false;

    this->_desk->worker->run([this, &done, &frame, id](void) {done = this->_windows->place(id, frame);});
    return done;
}

bool DeskWindows::close(const std::uint64_t id)
{
    bool done = false;

    this->_desk->worker->run([this, &done, id](void) {done = this->_windows->close(id);});
    return done;
}

std::optional<std::uint64_t> DeskWindows::focused(void)
{
    const std::vector<x::desktop::WindowInfo> windows = this->list();

    if (windows.empty()) return std::nullopt;
    return windows.front().id;
}

/* hidden desktop */
x::desktop::HiddenDesktop::HiddenDesktop(std::unique_ptr<Impl> impl): _impl{std::move(impl)}
{
    /* Nothing */
}

x::desktop::HiddenDesktop::~HiddenDesktop() = default;

std::unique_ptr<x::desktop::HiddenDesktop> x::desktop::HiddenDesktop::create(const x::desktop::HiddenOptions& options, std::string& error)
{
    static std::atomic<unsigned> count{0};
    std::unique_ptr<Impl> desktop = std::make_unique<Impl>();
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {};

    error.clear();
    if (options.size.width <= 0 || options.size.height <= 0 || options.size.width > LONGEST_SIDE || options.size.height > LONGEST_SIDE) {
        error = "the size of a hidden desktop is between 1 and 16384";
        return nullptr;
    }
    desktop->size = options.size;
    desktop->masks = options.masks;
    desktop->name = std::format(HIDDEN_MARK "{}-{}", ::GetCurrentProcessId(), count++);
    desktop->desk = std::make_shared<Desk>();
    desktop->desk->handle = ::CreateDesktopW(x::desktop::to_wide(desktop->name).c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    desktop->job = ::CreateJobObjectW(nullptr, nullptr);
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (desktop->desk->handle == nullptr || desktop->job == nullptr
        || !::SetInformationJobObject(desktop->job, JobObjectExtendedLimitInformation, &limits, sizeof(limits))) {
        error = "Windows refused a desktop of its own";
        return nullptr;
    }

    const HDESK handle = desktop->desk->handle;
    bool seated = false;
    desktop->desk->worker = std::make_unique<x::desktop::Worker>([handle](void) {
        // xstyle: ignore-next 1 CPP-C-CAST (function pointer type, not a cast)
        using Aware = HANDLE (WINAPI*)(HANDLE);
        const HMODULE user = ::GetModuleHandleW(L"user32.dll");
        const Aware aware = user != nullptr
            ? reinterpret_cast<Aware>(reinterpret_cast<void*>(::GetProcAddress(user, "SetThreadDpiAwarenessContext"))) : nullptr;
        (void)::SetThreadDesktop(handle);
        // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
        if (aware != nullptr) (void)aware(reinterpret_cast<HANDLE>(static_cast<std::intptr_t>(-4)));
    });
    desktop->desk->worker->run([handle, &seated](void) {seated = ::GetThreadDesktop(::GetCurrentThreadId()) == handle;});
    if (!seated) {
        error = "no thread could be put on the hidden desktop";
        return nullptr;
    }
    return std::make_unique<x::desktop::HiddenDesktop>(std::move(desktop));
}

x::desktop::Session x::desktop::HiddenDesktop::session(void) const
{
    return {x::desktop::DisplayServer::Windows, x::desktop::Compositor::Unknown, false, this->_impl->name};
}

std::map<std::string, std::string> x::desktop::HiddenDesktop::environment(void) const
{
    return {{"X_DESKTOP", this->_impl->name}};
}

bool x::desktop::HiddenDesktop::start(const std::string& program, const std::vector<std::string>& args, std::string& error)
{
    std::filesystem::path path(x::desktop::to_wide(program));
    std::error_code failed;

    error.clear();
    if (program.find_first_of("\\/") == std::string::npos) path = x::app::find_program(program).value_or(std::filesystem::path{});
    if (path.empty() || !std::filesystem::is_regular_file(path, failed)) {
        error = "program not found: " + program;
        return false;
    }

    std::wstring extension = path.extension().wstring();
    (void)::CharLowerBuffW(extension.data(), static_cast<DWORD>(extension.size()));
    if (extension == L".bat" || extension == L".cmd") {
        error = "a script is not started by itself in a hidden desktop: " + program;
        return false;
    }

    std::vector<std::string> words = {x::desktop::from_wide(path.wstring())};
    words.insert(words.end(), args.begin(), args.end());
    std::wstring line = x::app::platform::command_line(words);
    std::wstring desktop = x::desktop::to_wide(this->_impl->name);
    STARTUPINFOW startup = {};
    PROCESS_INFORMATION process = {};

    startup.cb = sizeof(startup);
    startup.lpDesktop = desktop.data();
    // Suspended: in the job before it can start another program
    if (!::CreateProcessW(path.c_str(), line.data(), nullptr, nullptr, FALSE, CREATE_SUSPENDED | CREATE_NEW_PROCESS_GROUP,
            nullptr, nullptr, &startup, &process)) {
        error = "cannot start " + program;
        return false;
    }

    const bool tied = ::AssignProcessToJobObject(this->_impl->job, process.hProcess) != 0;
    if (tied) {
        (void)::ResumeThread(process.hThread);
    } else {
        (void)::TerminateProcess(process.hProcess, 1);
        error = "cannot tie " + program + " to the hidden desktop";
    }
    (void)::CloseHandle(process.hThread);
    (void)::CloseHandle(process.hProcess);
    return tied;
}

// xstyle: ignore-next 2 CPP-SINGLE-STATEMENT (Impl is only known in this file)
std::unique_ptr<x::desktop::IScreen> x::desktop::HiddenDesktop::screen(void)
{
    return x::desktop::create_masked_screen(std::make_unique<HiddenCamera>(this->_impl->desk, this->_impl->size), this->_impl->masks);
}

// xstyle: ignore-next 2 CPP-SINGLE-STATEMENT (Impl is only known in this file)
std::unique_ptr<x::desktop::IInjector> x::desktop::HiddenDesktop::injector(void)
{
    return std::make_unique<MessageInjector>(this->_impl->desk, this->_impl->size);
}

std::unique_ptr<x::desktop::IWindows> x::desktop::HiddenDesktop::windows(void)
{
    x::desktop::WindowsOptions options;
    std::string error;

    options.session = this->session();

    std::unique_ptr<x::desktop::IWindows> windows = x::desktop::create_windows(options, error);
    if (!windows) return nullptr;
    return std::make_unique<DeskWindows>(this->_impl->desk, std::move(windows));
}

std::size_t x::desktop::HiddenDesktop::memory(void) const
{
    std::vector<ULONG_PTR> buffer(LISTED_PROCESSES + 1); // two counts of 32 bits, then the ids
    JOBOBJECT_BASIC_PROCESS_ID_LIST* list = reinterpret_cast<JOBOBJECT_BASIC_PROCESS_ID_LIST*>(buffer.data());
    std::size_t total = 0;

    if (!::QueryInformationJobObject(this->_impl->job, JobObjectBasicProcessIdList, list,
            static_cast<DWORD>(buffer.size() * sizeof(ULONG_PTR)), nullptr) && ::GetLastError() != ERROR_MORE_DATA)
        return 0;

    const std::set<ULONG_PTR> ids(list->ProcessIdList, list->ProcessIdList + list->NumberOfProcessIdsInList);
    for (const x::app::ProcessInfo& process: x::app::processes())
        if (ids.contains(static_cast<ULONG_PTR>(process.pid))) total += static_cast<std::size_t>(process.memory);
    return total;
}
