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
#include <system_error>
#include <sys/stat.h>
#include <unistd.h>

bool x::app::platform::elevated(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return ::geteuid() == 0;
}

// The path and all its folders: of root, writable by no group nor other
static void check_kept_by_root(const std::filesystem::path& path)
{
    struct stat info = {};

    for (std::filesystem::path part = path;; part = part.parent_path()) {
        if (::stat(part.c_str(), &info) != 0 || info.st_uid != 0 || (info.st_mode & (S_IWGRP | S_IWOTH)) != 0)
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "not kept by root alone: " + part.string());
        if (part == part.root_path()) return;
    }
}

std::filesystem::path x::app::platform::trusted_program(const std::filesystem::path& program)
{
    std::error_code error;
    struct stat info = {};
    const std::filesystem::path real = program.is_absolute() ? std::filesystem::canonical(program, error) : std::filesystem::path();

    if (real.empty() || error || ::stat(real.c_str(), &info) != 0 || !S_ISREG(info.st_mode) || (info.st_mode & S_IXUSR) == 0)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "not the absolute path of a program: " + program.string());
    check_kept_by_root(program); // where a link is
    check_kept_by_root(real); // and where it leads: that one is run
    return real;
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
