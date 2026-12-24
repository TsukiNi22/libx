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
##  @file machine.cpp

File Description:
##  State of the machine on Windows
\**************************************************************/

// xstyle: ignore-next 1 CPP-INCLUDE-ORDER (winsock2.h before windows.h)
#define _Attribute
#include <utils/utils.hpp>
#include "x/app/platform/machine.hpp"
#include <algorithm>
#include <array>
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2ipdef.h>
#include <windows.h>
#include <iphlpapi.h>

//----------------------------------------------------------------//
/* FUNCTION */

static std::uint64_t value_of(const FILETIME& time)
{
    return (static_cast<std::uint64_t>(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}

static void read_ticks(x::app::platform::CpuTicks& ticks)
{
    FILETIME idle = {};
    FILETIME kernel = {};
    FILETIME user = {};

    if (!::GetSystemTimes(&idle, &kernel, &user)) return;
    ticks.total = value_of(kernel) + value_of(user); // the idle time is in the one of the kernel
    ticks.busy = ticks.total - std::min(value_of(idle), ticks.total);
}

static void read_memory(x::app::MachineState& state)
{
    MEMORYSTATUSEX memory = {};

    memory.dwLength = sizeof(memory);
    if (!::GlobalMemoryStatusEx(&memory)) return;
    state.memory = {.used = memory.ullTotalPhys - memory.ullAvailPhys, .total = memory.ullTotalPhys, .available = memory.ullAvailPhys};

    // The page file: what can be committed over the physical memory
    const std::uint64_t total = memory.ullTotalPageFile - std::min(memory.ullTotalPhys, memory.ullTotalPageFile);
    const std::uint64_t committed = memory.ullTotalPageFile - std::min(memory.ullAvailPageFile, memory.ullTotalPageFile);
    const std::uint64_t used = std::min(committed - std::min(state.memory.used, committed), total);
    state.swap = {.used = used, .total = total, .available = total - used};
    state.pressure = static_cast<double>(memory.dwMemoryLoad) / 100;
}

static void read_disks(std::vector<x::app::DiskUse>& disks)
{
    const DWORD drives = ::GetLogicalDrives();

    for (int letter = 0; letter < 26; ++letter) {
        const std::array<wchar_t, 4> mount = {static_cast<wchar_t>(L'A' + letter), L':', L'\\', L'\0'};
        ULARGE_INTEGER total = {};
        ULARGE_INTEGER free = {};
        if ((drives & (1u << letter)) == 0 || ::GetDriveTypeW(mount.data()) != DRIVE_FIXED) continue;
        if (!::GetDiskFreeSpaceExW(mount.data(), nullptr, &total, &free)) continue; // locked volume
        disks.push_back({.mount = mount.data(), .used = total.QuadPart - std::min(free.QuadPart, total.QuadPart), .total = total.QuadPart});
    }
}

static std::optional<x::app::BatteryState> read_battery(void)
{
    SYSTEM_POWER_STATUS power = {};

    // Flag 128: no battery, 255: unknown
    if (!::GetSystemPowerStatus(&power) || (power.BatteryFlag & 128) != 0 || power.BatteryLifePercent > 100) return std::nullopt;

    x::app::BatteryState battery;
    battery.percent = power.BatteryLifePercent;
    battery.charging = power.ACLineStatus == 1;
    if (!battery.charging && power.BatteryLifeTime != static_cast<DWORD>(-1))
        battery.remaining = std::chrono::minutes(power.BatteryLifeTime / 60);
    return battery;
}

// The physical interfaces: the virtual ones count the same bytes again
static void read_network(x::app::MachineState& state)
{
    MIB_IF_TABLE2* table = nullptr;

    if (::GetIfTable2(&table) != NO_ERROR) return;
    for (ULONG i = 0; i < table->NumEntries; ++i) {
        const MIB_IF_ROW2& row = table->Table[i];
        if (!row.InterfaceAndOperStatusFlags.HardwareInterface || row.Type == IF_TYPE_SOFTWARE_LOOPBACK) continue;
        state.received += row.InOctets;
        state.sent += row.OutOctets;
    }
    ::FreeMibTable(table);
}

// No temperature without a driver of the maker
bool x::app::platform::read_machine(const std::filesystem::path&, x::app::MachineState& state, x::app::platform::CpuTicks& ticks)
{
    read_ticks(ticks);
    read_memory(state);
    read_disks(state.disks);
    read_network(state);
    state.battery = read_battery();
    return true;
}
