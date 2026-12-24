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
##  Processes of macOS
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/process/list.hpp"
#include <mach/mach_time.h>
#include <sys/sysctl.h>
#include <libproc.h>
#include <cstring>
#include <array>

//----------------------------------------------------------------//
/* FUNCTION */

// The arguments of a program: their count, its path, padding, then the words ended by NUL
static std::string command_of(const pid_t pid)
{
    std::array<int, 3> name = {CTL_KERN, KERN_PROCARGS2, pid};
    std::size_t size = 0;
    int count = 0;
    std::string command;

    if (::sysctl(name.data(), 3, nullptr, &size, nullptr, 0) != 0 || size < sizeof(count)) return command;

    std::vector<char> buffer(size);
    if (::sysctl(name.data(), 3, buffer.data(), &size, nullptr, 0) != 0 || size < sizeof(count)) return command;
    std::memcpy(&count, buffer.data(), sizeof(count));

    std::size_t at = sizeof(count);
    while (at < size && buffer[at] != '\0')
        ++at;
    while (at < size && buffer[at] == '\0')
        ++at;
    for (int word = 0; word < count && at < size; ++word) {
        const std::size_t length = ::strnlen(buffer.data() + at, size - at);
        if (word > 0) command += ' ';
        command.append(buffer.data() + at, length);
        at += length + 1;
    }
    return command;
}

std::vector<x::app::ProcessInfo> x::app::processes(void)
{
    std::array<int, 3> name = {CTL_KERN, KERN_PROC, KERN_PROC_ALL};
    std::vector<x::app::ProcessInfo> found;
    mach_timebase_info_data_t base = {};
    std::size_t size = 0;

    (void)::mach_timebase_info(&base);
    if (::sysctl(name.data(), 3, nullptr, &size, nullptr, 0) != 0) return found;

    std::vector<struct kinfo_proc> entries(size / sizeof(struct kinfo_proc) + 32); // some start meanwhile
    size = entries.size() * sizeof(struct kinfo_proc);
    if (::sysctl(name.data(), 3, entries.data(), &size, nullptr, 0) != 0) return found;
    entries.resize(size / sizeof(struct kinfo_proc));

    for (const struct kinfo_proc& entry: entries) {
        const pid_t pid = entry.kp_proc.p_pid;
        std::array<char, 2 * MAXCOMLEN + 1> longName = {};
        struct proc_taskinfo task = {};
        x::app::ProcessInfo process;

        process.pid = pid;
        process.parent = entry.kp_eproc.e_ppid;
        process.name = ::proc_name(pid, longName.data(), longName.size()) > 0 ? longName.data() : entry.kp_proc.p_comm;
        process.command = command_of(pid);
        process.started = std::chrono::system_clock::time_point(std::chrono::duration_cast<std::chrono::system_clock::duration>(
            std::chrono::seconds(entry.kp_proc.p_starttime.tv_sec) + std::chrono::microseconds(entry.kp_proc.p_starttime.tv_usec)));
        // Not told for the processes of another account
        if (base.denom != 0 && ::proc_pidinfo(pid, PROC_PIDTASKINFO, 0, &task, sizeof(task)) == sizeof(task)) {
            const std::uint64_t time = task.pti_total_user + task.pti_total_system;
            process.cpu = std::chrono::milliseconds(time * base.numer / base.denom / 1000000);
            process.memory = task.pti_resident_size;
        }
        found.push_back(std::move(process));
    }
    return found;
}
