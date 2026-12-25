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
##  Request to stop: a signal writes in a pipe the wait reads
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/process/stop.hpp"
#include <algorithm>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <poll.h>
#include <cerrno>
#include <array>
#include <mutex>

//----------------------------------------------------------------//
/* GLOBAL */

static std::array<int, 2> ends = {-1, -1}; // written by the handler, never read: a request stays

//----------------------------------------------------------------//
/* FUNCTION */

static void asked(const int)
{
    const int kept = errno;
    const char byte = 1;

    (void)!::write(ends[1], &byte, 1); // full pipe: already asked
    errno = kept;
}

static void open_ends(void)
{
    static std::mutex lock;
    const std::lock_guard<std::mutex> held(lock);

    if (ends[0] >= 0) return;
    if (::pipe(ends.data()) != 0) _unlikely {throw utils::exception::ErrorException(utils::exception::InternalCode::Process, "No pipe");} // xstyle: ignore LU-SYSCALL (opens the ends, libutils only holds them)
    for (const int end: ends) {
        (void)::fcntl(end, F_SETFD, FD_CLOEXEC);
        (void)::fcntl(end, F_SETFL, O_NONBLOCK);
    }
}

void x::app::catch_stop(const x::app::Repeat second)
{
    struct sigaction action = {};
    struct sigaction hangup = {};
    char byte = 0;

    open_ends();
    while (::read(ends[0], &byte, 1) == 1); // an earlier request
    action.sa_handler = asked;
    // The handler reset by the first one: the second ends the program
    action.sa_flags = SA_RESTART | (second == x::app::Repeat::Kills ? SA_RESETHAND : 0);
    (void)::sigaction(SIGINT, &action, nullptr);
    (void)::sigaction(SIGTERM, &action, nullptr);
    // Ignored (nohup, a detached start): stays ignored. A closed terminal can send it twice: never the last one
    action.sa_flags = SA_RESTART;
    if (::sigaction(SIGHUP, nullptr, &hangup) == 0 && hangup.sa_handler != SIG_IGN) (void)::sigaction(SIGHUP, &action, nullptr);
}

void x::app::request_stop(void)
{
    open_ends();
    asked(0);
}

void x::app::interrupt(void) // xstyle: ignore CPP-SINGLE-STATEMENT (same declaration as on Windows)
{
    (void)::raise(SIGINT);
}

bool x::app::wait_stop(const std::chrono::milliseconds timeout)
{
    const bool forever = timeout == std::chrono::milliseconds::max();
    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    struct pollfd ready = {};

    open_ends();
    ready.fd = ends[0];
    ready.events = POLLIN;
    while (true) {
        const std::chrono::milliseconds spent = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
        const long long left = forever ? -1 : std::clamp<long long>((timeout - spent).count(), 0, 60000);
        const int count = ::poll(&ready, 1, static_cast<int>(left));
        if (count > 0) return true;
        if (count < 0 && errno != EINTR) return false;
        if (count == 0 && !forever && spent >= timeout) return false;
    }
}
