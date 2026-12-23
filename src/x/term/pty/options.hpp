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
##  @file options.hpp

File Description:
##  Environment and size given to the process of a terminal
\**************************************************************/

#ifndef X_TERM_PTY_OPTIONS_H
    #define X_TERM_PTY_OPTIONS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>     // _nodiscard
    #include "x/term/pty/IPty.hpp" // x::term::PtyOptions, Size
    #include <string>              // std::string
    #include <vector>              // std::vector
    #include <map>                 // std::map

// Internal: what both systems do with the options of a terminal
namespace x::term::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Variables of the process: those given, a terminal of 256 colors and true colors, then what the options change
_nodiscard std::map<std::string, std::string> child_environment(const std::vector<std::string>& current, const x::term::PtyOptions& options);
_nodiscard x::term::Size clamp_size(const x::term::Size size); // what a system accepts

} // namespace end

#endif /* X_TERM_PTY_OPTIONS_H */
