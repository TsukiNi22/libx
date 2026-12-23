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
##  Doctor checks of the terminal
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/tui/terminal/capabilities.hpp"
#include "x/term/tui/terminal/ITerminal.hpp"
#include "x/term/pty/Pty.hpp"
#include "x/term/doctor.hpp"

void x::term::add_checks(x::app::Doctor& doctor)
{
    doctor.add("pty", [](void) -> x::app::CheckResult {
        if (x::term::Pty::available()) return {x::app::Health::Ok, "pseudo terminals available", ""};
        return {x::app::Health::Failure, "no pseudo terminal", "Linux: /dev/ptmx must be usable; Windows: 10 1809 or later"};
    });
    doctor.add("terminal", [](void) -> x::app::CheckResult {
        const x::term::Capabilities capabilities = x::term::detect_capabilities();

        if (!x::term::is_terminal()) return {x::app::Health::Warning, "not run in a terminal", "the terminal interface needs one"};
        if (!capabilities.ansi) return {x::app::Health::Warning, "terminal without escape sequences", "set TERM, ex: xterm-256color"};
        std::string detail = "colors: ";

        switch (capabilities.depth) {
            case x::term::Depth::TrueColor: detail += "true color"; break;
            case x::term::Depth::Ansi256:   detail += "256";        break;
            case x::term::Depth::Ansi16:    detail += "16";         break;
            case x::term::Depth::None:      detail += "none";       break;
        }
        detail += std::string(", unicode: ") + (capabilities.unicode ? "yes" : "no") + ", mouse: " + (capabilities.mouse ? "yes" : "no");
        return {x::app::Health::Ok, detail, ""};
    });
}
