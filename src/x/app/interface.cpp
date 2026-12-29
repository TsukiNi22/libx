/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file interface.cpp

File Description:
##  Which interface a program opens when nothing says it
\**************************************************************/

#define _Attribute
#define _Arguments
#include <utils/utils.hpp>
#include "x/app/environment.hpp"
#include "x/app/interface.hpp"
#ifdef _WIN32
    #include <windows.h>
    #include <cstdio>
    #include <io.h>
#else
    #include <unistd.h>
#endif
#include <format>
#include <array>

//----------------------------------------------------------------//
/* FUNCTION */
// A terminal interface asked by name is tried even without a terminal
_nodiscard static bool can(const x::app::Interface interface, const x::app::Interface asked, const x::app::Launch& launch,
    const x::app::Usable& usable)
{
    switch (interface) {
        case x::app::Interface::Tty: return usable.tty && (launch.terminal || asked == interface);
        case x::app::Interface::Gui: return usable.gui && launch.display;
        case x::app::Interface::Web: return usable.web;
        default:                     return false;
    }
}

x::app::Launch x::app::process_launch(void)
{
    x::app::Launch launch;

    #ifdef _WIN32
        DWORD processes[2] = {};

        // Alone in its console: Windows made it for this program, nobody typed there
        launch.terminal = _isatty(_fileno(stdin)) != 0 && _isatty(_fileno(stdout)) != 0
            && ::GetConsoleProcessList(processes, 2) > 1;
    #else
        launch.terminal = ::isatty(STDIN_FILENO) != 0 && ::isatty(STDOUT_FILENO) != 0;
    #endif
    launch.display = x::app::has_display();
    return launch;
}

std::optional<x::app::Interface> x::app::interface_named(std::string_view name)
{
    for (const x::app::Interface interface: {x::app::Interface::Auto, x::app::Interface::Tty, x::app::Interface::Gui,
            x::app::Interface::Web})
        if (x::app::interface_name(interface) == name) return interface;
    return std::nullopt;
}

std::string_view x::app::interface_name(const x::app::Interface interface)
{
    switch (interface) {
        case x::app::Interface::Tty: return "tty";
        case x::app::Interface::Gui: return "gui";
        case x::app::Interface::Web: return "web";
        default:                     return "auto";
    }
}

x::app::Chosen x::app::choose_interface(const x::app::Interface asked, const x::app::Interface setting,
    const x::app::Launch& launch, const x::app::Usable& usable)
{
    const x::app::Interface wanted = asked != x::app::Interface::Auto ? asked : setting;
    x::app::Chosen chosen;

    if (wanted != x::app::Interface::Auto) chosen.interface = wanted;
    else if (launch.terminal) chosen.interface = x::app::Interface::Tty;
    else if (launch.display) chosen.interface = x::app::Interface::Gui;
    else {
        chosen.notice = "started neither from a terminal nor from a desktop: no interface to open";
        return chosen;
    }
    if (can(*chosen.interface, asked, launch, usable)) return chosen;

    const x::app::Interface refused = *chosen.interface;
    const std::array<x::app::Interface, 2> others = launch.terminal
        ? std::array{x::app::Interface::Tty, x::app::Interface::Gui}
        : std::array{x::app::Interface::Gui, x::app::Interface::Tty};

    for (const x::app::Interface other: others) {
        if (other == refused || !can(other, asked, launch, usable)) continue;
        chosen.interface = other;
        chosen.notice = std::format("the {} interface cannot start here: opening the {} one",
            x::app::interface_name(refused), x::app::interface_name(other));
        return chosen;
    }
    chosen.interface = std::nullopt;
    chosen.notice = std::format("the {} interface cannot start here and no other one can",
        x::app::interface_name(refused));
    return chosen;
}
