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
##  Keys of a Windows session (low level keyboard hook, its own thread)
\**************************************************************/

#define WIN32_LEAN_AND_MEAN
#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/windows/wide.hpp"
#include "x/desktop/input/ICapture.hpp"
#include "x/desktop/input/keymap.hpp"
#include <condition_variable>
#include <windows.h>
#include <future>
#include <thread>
#include <deque>
#include <mutex>

//----------------------------------------------------------------//
/* DEFINE */

#define QUEUE_LIMIT 1024 // keys not read yet, the oldest are dropped
#define FAKE_CONTROL 0x21D // scan code of the left control Windows sends with AltGr
#define KEEP_STATE 4 // ToUnicodeEx: the dead key state of the user is left alone

//----------------------------------------------------------------//
/* CLASS */

class WinCapture final: public x::desktop::ICapture {
    private:
        std::mutex _lock; // the queue
        std::condition_variable _arrived;
        std::deque<x::desktop::CapturedKey> _keys;
        std::string _error;
        bool _altgr = false; // of the thread of the hook only
        DWORD _threadId = 0;
        std::jthread _thread; // last: stopped before what it uses dies

        // ---------- Pre-Function -------- //
        void run_(std::promise<bool>& started);

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::optional<x::desktop::CapturedKey> next(const std::chrono::milliseconds timeout) override;
        _cold _nodiscard bool start(void); // false: the hook is refused
        void press(const KBDLLHOOKSTRUCT& event, const bool down); // called by the hook

        // ------------ Function ---------- //
        _nodiscard std::string error(void) const override {return this->_error;};

        // ----------- Destructor --------- //
        ~WinCapture() override;
};

//----------------------------------------------------------------//
/* TOOLS */

// The hook has no user pointer, it is called on the thread which set it
static thread_local WinCapture* capture_of_thread = nullptr;

_hot static LRESULT CALLBACK on_key(const int code, const WPARAM message, const LPARAM data)
{
    if (code == HC_ACTION && capture_of_thread != nullptr)
        capture_of_thread->press(*reinterpret_cast<const KBDLLHOOKSTRUCT*>(data), message == WM_KEYDOWN || message == WM_SYSKEYDOWN);
    return ::CallNextHookEx(nullptr, code, message, data);
}

_hot static bool held(const int key)
{
    return (::GetAsyncKeyState(key) & 0x8000) != 0;
}

// What the layout of the front window types, "" for a key without character
_hot static std::string typed(const DWORD key, const DWORD scancode, const bool shift, const bool altgr)
{
    BYTE state[256] = {};
    wchar_t text[8];

    if (shift) state[VK_SHIFT] = 0x80;
    if (altgr) state[VK_CONTROL] = state[VK_MENU] = 0x80;
    state[VK_CAPITAL] = static_cast<BYTE>(::GetKeyState(VK_CAPITAL) & 1);

    const HKL layout = ::GetKeyboardLayout(::GetWindowThreadProcessId(::GetForegroundWindow(), nullptr));
    const int length = ::ToUnicodeEx(key, scancode, state, text, 8, KEEP_STATE, layout);
    if (length <= 0 || text[0] < 0x20 || text[0] == 0x7F) return "";
    return x::desktop::from_wide(std::wstring_view(text, static_cast<std::size_t>(length)));
}

//----------------------------------------------------------------//
/* FUNCTION */

void WinCapture::press(const KBDLLHOOKSTRUCT& event, const bool down)
{
    if (event.vkCode == VK_RMENU && !down) this->_altgr = false;
    if (event.vkCode == VK_LCONTROL && event.scanCode == FAKE_CONTROL) {
        this->_altgr = this->_altgr || down;
        return;
    }
    if (!down) return;

    const DWORD vk = event.vkCode; // the async state does not have this key yet
    x::desktop::CapturedKey key;

    key.code = std::string(x::desktop::code_from_scancode(static_cast<std::uint16_t>(event.scanCode), (event.flags & LLKHF_EXTENDED) != 0));
    key.shift = held(VK_SHIFT) || vk == VK_LSHIFT || vk == VK_RSHIFT;
    key.meta = held(VK_LWIN) || held(VK_RWIN) || vk == VK_LWIN || vk == VK_RWIN;
    key.ctrl = held(VK_RCONTROL) || vk == VK_RCONTROL || vk == VK_LCONTROL || (held(VK_LCONTROL) && !this->_altgr);
    key.alt = held(VK_LMENU) || vk == VK_LMENU || ((held(VK_RMENU) || vk == VK_RMENU) && !this->_altgr);
    key.text = typed(vk, event.scanCode, key.shift, this->_altgr);
    {
        std::lock_guard<std::mutex> lock(this->_lock);
        if (this->_keys.size() >= QUEUE_LIMIT) this->_keys.pop_front();
        this->_keys.push_back(std::move(key));
    }
    this->_arrived.notify_one();
}

void WinCapture::run_(std::promise<bool>& started)
{
    MSG message;

    this->_threadId = ::GetCurrentThreadId();
    capture_of_thread = this;
    (void)::PeekMessageW(&message, nullptr, WM_USER, WM_USER, PM_NOREMOVE); // the queue exists before anything is posted
    const HHOOK hook = ::SetWindowsHookExW(WH_KEYBOARD_LL, &on_key, ::GetModuleHandleW(nullptr), 0);
    started.set_value(hook != nullptr);
    if (hook == nullptr) return;
    while (::GetMessageW(&message, nullptr, 0, 0) > 0); // the hook is called from here
    (void)::UnhookWindowsHookEx(hook);
}

bool WinCapture::start(void)
{
    std::promise<bool> started;
    std::future<bool> answer = started.get_future();

    this->_thread = std::jthread([this, &started](void) {this->run_(started);});

    const bool hooked = answer.get();
    if (!hooked) this->_thread.join(); // nothing to post to later
    return hooked;
}

std::optional<x::desktop::CapturedKey> WinCapture::next(const std::chrono::milliseconds timeout)
{
    std::unique_lock<std::mutex> lock(this->_lock);

    if (!this->_arrived.wait_for(lock, timeout, [this](void) {return !this->_keys.empty();})) return std::nullopt;

    x::desktop::CapturedKey key = std::move(this->_keys.front());
    this->_keys.pop_front();
    return key;
}

WinCapture::~WinCapture()
{
    if (this->_thread.joinable()) (void)::PostThreadMessageW(this->_threadId, WM_QUIT, 0, 0);
}

std::unique_ptr<x::desktop::ICapture> x::desktop::create_capture(std::string& error, const x::desktop::Session& session)
{
    std::unique_ptr<WinCapture> capture = std::make_unique<WinCapture>();

    error.clear();
    if (session.display != x::desktop::DisplayServer::Windows) {
        error = "no graphical session";
        return nullptr;
    }
    if (!capture->start()) {
        error = "Windows refuses the keyboard hook";
        return nullptr;
    }
    return capture;
}
