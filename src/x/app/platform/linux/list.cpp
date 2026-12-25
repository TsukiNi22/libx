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
##  Processes of Linux, read from /proc
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/process/list.hpp"
#include <filesystem>
#include <unistd.h>
#include <charconv>
#include <fstream>
#include <sstream>

static constexpr std::size_t NAME_KEPT = 15; // of the name the kernel keeps

//----------------------------------------------------------------//
/* FUNCTION */

static std::string contents(const std::filesystem::path& file)
{
    std::ifstream stream(file, std::ios::binary);
    std::ostringstream text;

    text << stream.rdbuf(); // a process which ends meanwhile fails the read: nothing thrown
    return text.str();
}

static std::chrono::system_clock::time_point boot_time(void)
{
    const std::string stat = contents("/proc/stat");
    const std::size_t found = stat.find("\nbtime ");
    long long seconds = 0;

    if (found != std::string::npos) (void)std::from_chars(stat.data() + found + 7, stat.data() + stat.size(), seconds);
    return std::chrono::system_clock::time_point(std::chrono::seconds(seconds));
}

// Words ended by NUL, as one line. A kernel thread has none
static std::string command_of(const std::filesystem::path& folder)
{
    std::string command = contents(folder / "cmdline");

    while (!command.empty() && command.back() == '\0')
        command.pop_back();
    for (char& c: command)
        if (c == '\0') c = ' ';
    return command;
}

std::vector<x::app::ProcessInfo> x::app::processes(void)
{
    static const std::chrono::system_clock::time_point boot = boot_time();
    static const long ticks = ::sysconf(_SC_CLK_TCK);
    static const long page = ::sysconf(_SC_PAGESIZE);
    std::vector<x::app::ProcessInfo> found;
    std::error_code error;

    for (std::filesystem::directory_iterator entry("/proc", error), end; !error && entry != end; entry.increment(error)) {
        const std::string number = entry->path().filename().string();
        x::app::ProcessInfo process;

        if (number.find_first_not_of("0123456789") != std::string::npos) continue;

        // "pid (name) state ppid ...": the name may hold spaces and parentheses
        const std::string stat = contents(entry->path() / "stat");
        const std::size_t open = stat.find('(');
        const std::size_t close = stat.rfind(')');
        if (open == std::string::npos || close == std::string::npos) continue; // ended meanwhile

        std::istringstream rest(stat.substr(close + 1));
        std::vector<std::string> fields;
        for (std::string field; rest >> field;)
            fields.push_back(field);
        if (fields.size() < 22) continue;
        // Ended, not yet collected by its parent (a container may never do it): not a process anymore
        if (fields[0] == "Z" || fields[0] == "X") continue;

        process.pid = std::stoll(number);
        process.parent = std::stoll(fields[1]);
        process.name = stat.substr(open + 1, close - open - 1);
        process.command = command_of(entry->path());
        process.started = boot + std::chrono::milliseconds(std::stoll(fields[19]) * 1000 / ticks);
        process.cpu = std::chrono::milliseconds((std::stoll(fields[11]) + std::stoll(fields[12])) * 1000 / ticks);
        process.memory = static_cast<std::uint64_t>(std::stoll(fields[21])) * static_cast<std::uint64_t>(page);
        // The name cut by the kernel, taken whole from the program of the command
        if (process.name.size() == NAME_KEPT) {
            const std::string program = std::filesystem::path(process.command.substr(0, process.command.find(' '))).filename().string();
            if (program.starts_with(process.name)) process.name = program;
        }
        found.push_back(std::move(process));
    }
    return found;
}
