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
##  @file sequences.hpp

File Description:
##  Sequences written when a terminal is taken and given back
\**************************************************************/

#ifndef X_TERM_SEQUENCES_H
    #define X_TERM_SEQUENCES_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _nodiscard
    #include "x/term/tui/terminal/ITerminal.hpp" // x::term::TerminalModes
    #include <string>                            // std::string

// Internal: what enter() and leave() write, the same on every system
namespace x::term::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::string enter_sequence(const x::term::TerminalModes& modes);
_nodiscard std::string leave_sequence(const x::term::TerminalModes& modes);

} // namespace end

#endif /* X_TERM_SEQUENCES_H */
