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
##  @file probe.cpp

File Description:
##  Running program and service of an application (Windows)
\**************************************************************/

// xstyle: ignore-next 1 CPP-INCLUDE-ORDER (windows.h first)
#define _Attribute
#include <utils/utils.hpp>
#include "x/suite/platform/probe.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

bool x::suite::platform::process_running(const std::string& name)
{
    const HANDLE snapshot = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    const std::string program = name + ".exe";
    PROCESSENTRY32 entry{};
    bool found = false;

    if (snapshot == INVALID_HANDLE_VALUE) return false;
    entry.dwSize = sizeof(entry);
    for (BOOL more = ::Process32First(snapshot, &entry); more && !found; more = ::Process32Next(snapshot, &entry))
        found = ::lstrcmpiA(entry.szExeFile, program.c_str()) == 0;
    (void)::CloseHandle(snapshot);
    return found;
}

// Windows has no user service
x::suite::ServiceState x::suite::platform::service_state(const std::string&, const std::string&) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return x::suite::ServiceState::None;
}
