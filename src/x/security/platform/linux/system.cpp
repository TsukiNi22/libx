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
##  @file system.cpp

File Description:
##  Linux side of the system calls of x::security
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/platform/system.hpp"
#include "x/app/process/Command.hpp"
#include "x/app/doctor/Doctor.hpp"
#include <cstdlib>
#include <chrono>

//----------------------------------------------------------------//
/* DEFINE */
#define X_KEYRING_TOOL "secret-tool"
#define X_KEYRING_TIMEOUT std::chrono::seconds(30) // the keyring may ask to be unlocked

_nodiscard bool x::security::platform::keyring_available(void)
{
    const char* bus = std::getenv("DBUS_SESSION_BUS_ADDRESS");

    return bus && *bus && x::app::find_program(X_KEYRING_TOOL).has_value();
}

_nodiscard std::optional<std::string> x::security::platform::keyring_get(const std::string& app, const std::string& attribute, const std::string& name)
{
    x::app::CommandResult result = x::app::run_command(X_KEYRING_TOOL, {"lookup", "application", app, attribute, name},
        {.timeout = X_KEYRING_TIMEOUT, .limit = 65536, .errors = x::app::ErrorOutput::Inherited});

    if (result.code != 0) return std::nullopt;
    while (!result.output.empty() && result.output.back() == '\n') result.output.pop_back();
    if (result.output.empty()) return std::nullopt;
    return std::move(result.output);
}

_nodiscard bool x::security::platform::keyring_set(const std::string& app, const std::string& attribute, const std::string& name, std::string_view secret)
{
    // The secret goes through the standard input, never in the arguments
    const x::app::CommandResult result = x::app::run_command(X_KEYRING_TOOL, {"store", "--label=" + app + " " + name, "application", app, attribute, name},
        {.input = secret, .timeout = X_KEYRING_TIMEOUT});

    return result.code == 0;
}

void x::security::platform::keyring_remove(const std::string& app, const std::string& attribute, const std::string& name)
{
    (void)x::app::run_command(X_KEYRING_TOOL, {"clear", "application", app, attribute, name}, {.timeout = X_KEYRING_TIMEOUT});
}

_nodiscard bool x::security::platform::protects(void) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return false; // the file is private (0600)
}

_nodiscard std::string x::security::platform::protect(std::string_view plain) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return std::string(plain);
}

_nodiscard std::optional<std::string> x::security::platform::unprotect(std::string_view stored) // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return std::string(stored);
}
