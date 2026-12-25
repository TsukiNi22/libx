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
##  @file stop.cpp

File Description:
##  Request to stop: the console events set an event the wait reads
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/process/stop.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <atomic>

//----------------------------------------------------------------//
/* GLOBAL */

static std::atomic<bool> repeatIgnored = false; // read by the thread of the console events

//----------------------------------------------------------------//
/* FUNCTION */

// Manual reset: a request stays until catch_stop()
static HANDLE stop_event(void)
{
    static const HANDLE event = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);

    if (event == nullptr) throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "No event");
    return event;
}

static BOOL WINAPI console_event(const DWORD event)
{
    if (!repeatIgnored && ::WaitForSingleObject(stop_event(), 0) == WAIT_OBJECT_0) return FALSE; // the second one ends the program
    (void)::SetEvent(stop_event());
    // The system kills the program as soon as this returns: the time given to end is left to the main thread
    if (event == CTRL_CLOSE_EVENT || event == CTRL_LOGOFF_EVENT || event == CTRL_SHUTDOWN_EVENT) ::Sleep(10000);
    return TRUE;
}

void x::app::catch_stop(const x::app::Repeat second)
{
    repeatIgnored = second == x::app::Repeat::Ignored;
    (void)::ResetEvent(stop_event());
    (void)::SetConsoleCtrlHandler(console_event, FALSE); // never twice
    (void)::SetConsoleCtrlHandler(console_event, TRUE);
}

void x::app::request_stop(void) // xstyle: ignore CPP-SINGLE-STATEMENT (windows.h kept out of the header)
{
    (void)::SetEvent(stop_event());
}

// Not raise(): the CRT signal would end the program past the handler of catch_stop()
void x::app::interrupt(void) // xstyle: ignore CPP-SINGLE-STATEMENT (windows.h kept out of the header)
{
    (void)::GenerateConsoleCtrlEvent(CTRL_C_EVENT, 0);
}

bool x::app::wait_stop(const std::chrono::milliseconds timeout)
{
    const DWORD wait = timeout == std::chrono::milliseconds::max() ? INFINITE
        : static_cast<DWORD>(std::clamp<long long>(timeout.count(), 0, INFINITE - 1));

    return ::WaitForSingleObject(stop_event(), wait) == WAIT_OBJECT_0;
}
