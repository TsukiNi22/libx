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
##  A key combination taken from every application: RegisterHotKey
\**************************************************************/

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/input/hotkey.hpp"
#include "x/desktop/hidden/mark.hpp"
#include <windows.h>
#include <future>

//----------------------------------------------------------------//
/* DEFINE */
#define HOTKEY_ID 1 // of the thread
#define NO_REPEAT 0x4000 // MOD_NOREPEAT

//----------------------------------------------------------------//
/* TOOLS */

// The messages of the combination arrive on the thread that registered it
_hot static void listen(const std::stop_token& stop, const x::desktop::KeyCombination& keys, const std::function<void(int)>& pressed,
    std::promise<bool> registered)
{
    MSG message = {};
    x::desktop::PressCounter counter;
    const UINT modifiers = NO_REPEAT | (keys.ctrl ? MOD_CONTROL : 0u) | (keys.alt ? MOD_ALT : 0u)
        | (keys.shift ? MOD_SHIFT : 0u) | (keys.super ? MOD_WIN : 0u);

    (void)::PeekMessageW(&message, nullptr, WM_USER, WM_USER, PM_NOREMOVE); // the queue exists before anyone posts to it
    if (::RegisterHotKey(nullptr, HOTKEY_ID, modifiers, keys.virtualKey) == FALSE) {
        registered.set_value(false);
        return;
    }
    {
        const DWORD thread = ::GetCurrentThreadId();
        const std::stop_callback wake(stop, [thread](void) {(void)::PostThreadMessageW(thread, WM_QUIT, 0, 0);});
        registered.set_value(true);
        while (!stop.stop_requested() && ::GetMessageW(&message, nullptr, 0, 0) > 0) {
            if (message.message != WM_HOTKEY || message.wParam != HOTKEY_ID) continue;
            // An exception of the caller does not end the process from a thread of the library
            try {
                pressed(counter.press(std::chrono::steady_clock::now()));
            } catch (const std::exception& e) {
                continue;
            }
        }
    }
    (void)::UnregisterHotKey(nullptr, HOTKEY_ID);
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
    if (session.display != x::desktop::DisplayServer::Windows) {
        error = "no graphical session";
        return nullptr;
    }
    if (x::desktop::is_hidden_session(session)) {
        error = "a hidden desktop has no keyboard to take a combination from";
        return nullptr;
    }

    std::promise<bool> registered;
    std::future<bool> done = registered.get_future();
    std::jthread thread([keys = *keys, pressed = std::move(pressed), registered = std::move(registered)](std::stop_token stop) mutable {
        listen(stop, keys, pressed, std::move(registered));
    });
    if (!done.get()) {
        error = x::desktop::combination_text(*keys) + " is taken by another program or reserved by Windows";
        return nullptr;
    }
    return std::make_unique<x::desktop::ThreadedHotKey>(x::desktop::combination_text(*keys), std::move(thread));
}
