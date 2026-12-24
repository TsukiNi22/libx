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
##  @file lock.cpp

File Description:
##  Locked session and sleep of Windows, told to a hidden window
\**************************************************************/

// xstyle: ignore-next 1 CPP-INCLUDE-ORDER (windows.h first)
#define _Attribute
#include <utils/utils.hpp>
#include "x/app/watch/LockWatch.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wtsapi32.h>
#include <future>
#include <thread>
#include <mutex>

static constexpr wchar_t WINDOW_CLASS[] = L"x::app::LockWatch";

//----------------------------------------------------------------//
/* STRUCT */

struct x::app::LockWatch::Impl {
    std::function<void(bool)> changed;
    HWND window = nullptr;
    bool locked = false;
    bool sleeping = false;
    bool told = false;
    bool last = false; // value given to `changed`
    mutable std::mutex lock;
    std::thread thread;

    void tell(const bool isLocked, const bool isSleeping);
    void first_state(void);
    void run(std::promise<void> ready);

    static LRESULT CALLBACK session_events(HWND window, UINT message, WPARAM kind, LPARAM data);
};

//----------------------------------------------------------------//
/* FUNCTION */

// Only the thread of the window writes: read without the lock here
void x::app::LockWatch::Impl::tell(const bool isLocked, const bool isSleeping)
{
    const bool value = isLocked || isSleeping;
    bool changedNow = false;
    {
        const std::lock_guard<std::mutex> held(this->lock);
        this->locked = isLocked;
        this->sleeping = isSleeping;
        this->told = true;
        changedNow = value != this->last;
        this->last = value;
    }
    if (changedNow && this->changed) {
        try {this->changed(value);} catch (...) {} // the watch goes on
    }
}

LRESULT CALLBACK x::app::LockWatch::Impl::session_events(HWND window, UINT message, WPARAM kind, LPARAM data)
{
    x::app::LockWatch::Impl* watch = reinterpret_cast<x::app::LockWatch::Impl*>(::GetWindowLongPtrW(window, GWLP_USERDATA));

    if (message == WM_DESTROY) {
        ::PostQuitMessage(0);
        return 0;
    }
    if (watch != nullptr && message == WM_WTSSESSION_CHANGE && (kind == WTS_SESSION_LOCK || kind == WTS_SESSION_UNLOCK))
        watch->tell(kind == WTS_SESSION_LOCK, watch->sleeping);
    if (watch != nullptr && message == WM_POWERBROADCAST) {
        if (kind == PBT_APMSUSPEND) watch->tell(watch->locked, true);
        if (kind == PBT_APMRESUMEAUTOMATIC || kind == PBT_APMRESUMESUSPEND) watch->tell(watch->locked, false);
        return TRUE;
    }
    return ::DefWindowProcW(window, message, kind, data);
}

// The state found at start, when the system gives it
void x::app::LockWatch::Impl::first_state(void)
{
    wchar_t* data = nullptr;
    DWORD size = 0;

    if (!::WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, WTS_CURRENT_SESSION, WTSSessionInfoEx, &data, &size)) return;

    const WTSINFOEXW* information = reinterpret_cast<const WTSINFOEXW*>(data);
    const LONG flags = information->Level == 1 ? information->Data.WTSInfoExLevel1.SessionFlags : WTS_SESSIONSTATE_UNKNOWN;
    if (flags == WTS_SESSIONSTATE_LOCK || flags == WTS_SESSIONSTATE_UNLOCK) {
        this->locked = flags == WTS_SESSIONSTATE_LOCK;
        this->last = this->locked;
        this->told = true;
    }
    ::WTSFreeMemory(data);
}

// The window belongs to this thread, which reads its messages
void x::app::LockWatch::Impl::run(std::promise<void> ready)
{
    const HINSTANCE instance = ::GetModuleHandleW(nullptr);
    WNDCLASSEXW kind = {};
    MSG message = {};

    kind.cbSize = sizeof(kind);
    kind.lpfnWndProc = session_events;
    kind.hInstance = instance;
    kind.lpszClassName = WINDOW_CLASS;
    (void)::RegisterClassExW(&kind); // already there for a second watch
    // Never shown, but a real one: a message only window gets no power broadcast
    this->window = ::CreateWindowExW(0, WINDOW_CLASS, L"", WS_OVERLAPPED, 0, 0, 0, 0, nullptr, nullptr, instance, nullptr);
    if (this->window != nullptr) {
        (void)::SetWindowLongPtrW(this->window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        if (::WTSRegisterSessionNotification(this->window, NOTIFY_FOR_THIS_SESSION)) this->first_state();
    }
    ready.set_value();
    if (this->window == nullptr) return;
    while (::GetMessageW(&message, nullptr, 0, 0) > 0)
        (void)::DispatchMessageW(&message);
}

std::optional<bool> x::app::LockWatch::locked(void) const
{
    const std::lock_guard<std::mutex> held(this->_impl->lock);

    if (!this->_impl->told) return std::nullopt;
    return this->_impl->last;
}

x::app::LockWatch::LockWatch(std::function<void(bool)> changed)
: _impl{std::make_unique<Impl>()}
{
    try {
        std::promise<void> ready;
        std::future<void> done = ready.get_future();

        this->_impl->changed = std::move(changed);
        this->_impl->thread = std::thread(&Impl::run, this->_impl.get(), std::move(ready));
        done.wait();
    } catch (...) {} // nothing is told
}

x::app::LockWatch::~LockWatch()
{
    // Closing destroys the window, which ends the loop of its thread
    if (this->_impl->window != nullptr) (void)::PostMessageW(this->_impl->window, WM_CLOSE, 0, 0);
    if (this->_impl->thread.joinable()) this->_impl->thread.join();
}
