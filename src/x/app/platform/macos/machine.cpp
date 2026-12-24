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
##  State of the machine on macOS
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/platform/machine.hpp"
#include <sys/sysctl.h>
#include <sys/socket.h>
#include <mach/mach.h>
#include <sys/param.h>
#include <sys/mount.h>
#include <net/if_dl.h>
#include <ifaddrs.h>
#include <algorithm>
#include <net/if.h>
#include <set>

//----------------------------------------------------------------//
/* FUNCTION */

static void read_ticks(x::app::platform::CpuTicks& ticks)
{
    host_cpu_load_info_data_t load = {};
    mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;

    if (::host_statistics(::mach_host_self(), HOST_CPU_LOAD_INFO, reinterpret_cast<host_info_t>(&load), &count) != KERN_SUCCESS) return;
    for (int state = 0; state < CPU_STATE_MAX; ++state)
        ticks.total += load.cpu_ticks[state];
    ticks.busy = ticks.total - load.cpu_ticks[CPU_STATE_IDLE];
}

static void read_memory(x::app::MachineState& state)
{
    vm_statistics64_data_t pages = {};
    mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
    struct xsw_usage swap = {};
    std::uint64_t total = 0;
    std::size_t size = sizeof(total);

    if (::sysctlbyname("hw.memsize", &total, &size, nullptr, 0) == 0
            && ::host_statistics64(::mach_host_self(), HOST_VM_INFO64, reinterpret_cast<host_info64_t>(&pages), &count) == KERN_SUCCESS) {
        state.memory.total = total;
        state.memory.available = std::min<std::uint64_t>((std::uint64_t{pages.free_count} + pages.inactive_count) * vm_kernel_page_size, total);
        state.memory.used = total - state.memory.available;
    }
    size = sizeof(swap);
    if (::sysctlbyname("vm.swapusage", &swap, &size, nullptr, 0) == 0)
        state.swap = {.used = swap.xsu_used, .total = swap.xsu_total, .available = swap.xsu_avail};
}

static void read_disks(std::vector<x::app::DiskUse>& disks)
{
    struct statfs* mounts = nullptr;
    const int count = ::getmntinfo(&mounts, MNT_NOWAIT);
    std::set<std::string> devices;

    for (int i = 0; i < count; ++i) {
        const struct statfs& mount = mounts[i];
        // The volumes of the system hidden by the Finder are left out, but "/"
        if ((mount.f_flags & MNT_LOCAL) == 0 || ((mount.f_flags & MNT_DONTBROWSE) != 0 && std::string_view(mount.f_mntonname) != "/")) continue;
        if (!std::string_view(mount.f_mntfromname).starts_with("/dev/") || !devices.insert(mount.f_mntfromname).second) continue;

        const std::uint64_t block = mount.f_bsize;
        disks.push_back({.mount = mount.f_mntonname, .used = (mount.f_blocks - mount.f_bfree) * block, .total = mount.f_blocks * block});
    }
}

static void read_network(x::app::MachineState& state)
{
    struct ifaddrs* interfaces = nullptr;

    if (::getifaddrs(&interfaces) != 0) return;
    for (const struct ifaddrs* entry = interfaces; entry != nullptr; entry = entry->ifa_next) {
        if (entry->ifa_addr == nullptr || entry->ifa_addr->sa_family != AF_LINK || entry->ifa_data == nullptr) continue;
        if ((entry->ifa_flags & IFF_LOOPBACK) != 0) continue;

        const struct if_data* counts = static_cast<const struct if_data*>(entry->ifa_data);
        state.received += counts->ifi_ibytes; // of 32 bits: they start again at 4 GiB
        state.sent += counts->ifi_obytes;
    }
    ::freeifaddrs(interfaces);
}

// Cards, battery, temperature and pressure need the frameworks of Apple: not read
bool x::app::platform::read_machine(const std::filesystem::path&, x::app::MachineState& state, x::app::platform::CpuTicks& ticks)
{
    read_ticks(ticks);
    read_memory(state);
    read_disks(state.disks);
    read_network(state);
    return false;
}
