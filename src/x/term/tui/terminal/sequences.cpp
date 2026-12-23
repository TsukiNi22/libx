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
##  @file sequences.cpp

File Description:
##  Escape sequences of the terminal modes
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/tui/terminal/sequences.hpp"

std::string x::term::platform::enter_sequence(const x::term::TerminalModes& modes)
{
    std::string out;

    if (modes.alternate) out += "\x1b[?1049h";
    out += "\x1b[?25l";
    if (modes.mouse) out += "\x1b[?1000h\x1b[?1006h";
    if (modes.mouse && modes.motion) out += "\x1b[?1003h";
    if (modes.paste) out += "\x1b[?2004h";
    if (modes.alternate) out += "\x1b[2J";
    return out;
}

std::string x::term::platform::leave_sequence(const x::term::TerminalModes& modes)
{
    std::string out = "\x1b[0m";

    if (modes.paste) out += "\x1b[?2004l";
    if (modes.mouse && modes.motion) out += "\x1b[?1003l";
    if (modes.mouse) out += "\x1b[?1000l\x1b[?1006l";
    out += "\x1b[?25h";
    if (modes.alternate) out += "\x1b[?1049l";
    return out;
}
