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
##  Running program and service of an application (Linux)
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/suite/platform/probe.hpp"
#include "x/app/service/Service.hpp"
#include <system_error>
#include <filesystem>
#include <algorithm>
#include <fstream>
#include <array>

static constexpr std::array<const char*, 3> SYSTEM_UNITS = {"/etc/systemd/user", "/usr/local/lib/systemd/user", "/usr/lib/systemd/user"};

// The first word of a file of /proc: comm ends with a line break, cmdline with a null byte
static std::string first_word(const std::filesystem::path& file, const char end)
{
    std::ifstream stream(file);
    std::string word;

    (void)std::getline(stream, word, end);
    return word;
}

bool x::suite::platform::process_running(const std::string& name)
{
    static constexpr std::size_t comm_length = 15; // the kernel cuts comm
    const std::string comm = name.substr(0, comm_length);
    std::error_code error;

    for (std::filesystem::directory_iterator it("/proc", error), end; !error && it != end; it.increment(error)) {
        const std::string id = it->path().filename().string();

        if (id.find_first_not_of("0123456789") != std::string::npos) continue;
        if (first_word(it->path() / "comm", '\n') != comm) continue;
        // A cut name: confirmed by the program of the command line
        if (name.size() <= comm_length || std::filesystem::path(first_word(it->path() / "cmdline", '\0')).filename() == name) return true;
    }
    return false;
}

x::suite::ServiceState x::suite::platform::service_state(const std::string& name, const std::string& systemctl)
{
    const x::app::Service service(name, systemctl);
    const std::string unit = name + ".service";
    std::error_code error;

    if (service.active()) return x::suite::ServiceState::Active;
    // The unit of the user, else one of the packages and of the administrator
    const bool installed = service.installed() || std::ranges::any_of(SYSTEM_UNITS,
        [&unit, &error](const char* folder) {return std::filesystem::exists(std::filesystem::path(folder) / unit, error);});

    if (!installed) return x::suite::ServiceState::None;
    return service.failed() ? x::suite::ServiceState::Failed : x::suite::ServiceState::Stopped;
}
