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
##  @file privilege.cpp

File Description:
##  Elevation of Linux and macOS (sudo, pkexec)
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/privilege.hpp"
#include "x/app/platform/system.hpp"
#include "x/app/doctor/Doctor.hpp"
#include <unistd.h>

bool x::app::platform::elevated(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return ::geteuid() == 0;
}

// A password window when the session has one, else the terminal
std::optional<x::app::Elevation> x::app::platform::elevation(void)
{
    const bool sudo = x::app::find_program("sudo").has_value();
    const bool pkexec = x::app::find_program("pkexec").has_value();

    if (x::app::platform::elevated()) return x::app::Elevation::None;
    if (sudo && x::app::platform::environment_path("SUDO_ASKPASS")) return x::app::Elevation::Askpass;
    if (pkexec && (x::app::platform::environment_path("WAYLAND_DISPLAY") || x::app::platform::environment_path("DISPLAY")))
        return x::app::Elevation::Pkexec;
    if (sudo && ::isatty(STDIN_FILENO) == 1) return x::app::Elevation::Sudo;
    return std::nullopt;
}

x::app::PrivilegedResult x::app::platform::run_uac(const std::vector<std::string>& command) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "no UAC here: " + x::app::shown_command(command));
}
