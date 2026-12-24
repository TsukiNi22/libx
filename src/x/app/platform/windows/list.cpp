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
##  @file list.cpp

File Description:
##  Processes of Windows
\**************************************************************/

// xstyle: ignore-next 1 CPP-INCLUDE-ORDER (windows.h first)
#define _Attribute
#include <utils/utils.hpp>
#include "x/app/process/list.hpp"
#include "x/app/platform/windows/ntdll.hpp"
#include <filesystem>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>
#include <winternl.h>
#include <psapi.h>

static constexpr std::uint64_t EPOCH_GAP = 116444736000000000ull; // from 1601 to 1970, in 100 ns
static constexpr int COMMAND_LINE_INFORMATION = 60; // ProcessCommandLineInformation

using Ticks = std::chrono::duration<std::int64_t, std::ratio<1, 10000000>>;

//----------------------------------------------------------------//
/* FUNCTION */

static std::string narrow(const std::wstring& text)
{
    const std::u8string utf8 = std::filesystem::path(text).u8string();

    return std::string(utf8.begin(), utf8.end());
}

static std::uint64_t ticks(const FILETIME& time)
{
    return (static_cast<std::uint64_t>(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}

static std::string command_of(const HANDLE process)
{
    using Query = LONG(WINAPI*)(HANDLE, ULONG, PVOID, ULONG, PULONG);
    static const Query query = x::app::platform::ntdll<Query>("NtQueryInformationProcess");
    ULONG size = 0;

    if (query == nullptr) return "";
    (void)query(process, COMMAND_LINE_INFORMATION, nullptr, 0, &size);
    if (size < sizeof(UNICODE_STRING)) return "";

    // The description of the text, then the text
    std::vector<std::uint64_t> buffer(size / sizeof(std::uint64_t) + 1);
    if (query(process, COMMAND_LINE_INFORMATION, buffer.data(), size, &size) < 0) return "";

    const UNICODE_STRING* text = reinterpret_cast<const UNICODE_STRING*>(buffer.data());
    return text->Buffer == nullptr ? "" : narrow(std::wstring(text->Buffer, text->Length / sizeof(wchar_t)));
}

// What is told only of a process that may be opened
static void details(x::app::ProcessInfo& process)
{
    const HANDLE handle = ::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(process.pid));
    FILETIME created = {};
    FILETIME ended = {};
    FILETIME kernel = {};
    FILETIME user = {};
    PROCESS_MEMORY_COUNTERS memory = {};

    if (handle == nullptr) return;
    if (::GetProcessTimes(handle, &created, &ended, &kernel, &user)) {
        process.started = std::chrono::system_clock::time_point(std::chrono::duration_cast<std::chrono::system_clock::duration>(
            Ticks(static_cast<std::int64_t>(ticks(created) - EPOCH_GAP))));
        process.cpu = std::chrono::duration_cast<std::chrono::milliseconds>(Ticks(static_cast<std::int64_t>(ticks(kernel) + ticks(user))));
    }
    if (::K32GetProcessMemoryInfo(handle, &memory, sizeof(memory))) process.memory = memory.WorkingSetSize;
    process.command = command_of(handle);
    (void)::CloseHandle(handle);
}

std::vector<x::app::ProcessInfo> x::app::processes(void)
{
    const HANDLE snapshot = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    std::vector<x::app::ProcessInfo> found;
    PROCESSENTRY32W entry = {};

    if (snapshot == INVALID_HANDLE_VALUE) return found;
    entry.dwSize = sizeof(entry);
    for (BOOL more = ::Process32FirstW(snapshot, &entry); more; more = ::Process32NextW(snapshot, &entry)) {
        x::app::ProcessInfo process;

        process.pid = entry.th32ProcessID;
        process.parent = entry.th32ParentProcessID;
        process.name = narrow(entry.szExeFile);
        details(process);
        found.push_back(std::move(process));
    }
    (void)::CloseHandle(snapshot);
    return found;
}
