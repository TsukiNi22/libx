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
##  @file doctor.cpp

File Description:
##  Checks of x::net in the --doctor report
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/net/doctor.hpp"
#include <array>

_cold void x::net::add_checks(x::app::Doctor& doctor)
{
    constexpr std::array<std::pair<const char*, const char*>, 5> programs = {{
        {"tailscale", "tailscale"},
        {"upnpc", "upnp"},
        {"bore", "bore"},
        {"cloudflared", "cloudflared"},
        {"ngrok", "ngrok"},
    }};

    for (const auto &[program, mode]: programs) {
        doctor.add(program, [program, mode] {
            const std::optional<std::filesystem::path> found = x::app::find_program(program);

            if (found) return x::app::CheckResult{x::app::Health::Ok, found->string(), ""};
            return x::app::CheckResult{x::app::Health::Warning, "not installed", std::string("Only needed for the ") + mode + " exposure"};
        });
    }
}
