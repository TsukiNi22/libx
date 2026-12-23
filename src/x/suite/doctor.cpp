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
##  Doctor checks of the suite
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/suite/doctor.hpp"

void x::suite::add_checks(x::app::Doctor& doctor, const std::string& curl)
{
    (void)doctor.add("update", [curl](void) {
        const std::optional<std::filesystem::path> program = x::app::find_program(curl);

        if (program.has_value()) return x::app::CheckResult{x::app::Health::Ok, program->string(), ""};
        return x::app::CheckResult{x::app::Health::Warning, curl + " not found: no update check", "install curl"};
    });
}
