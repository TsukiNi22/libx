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
##  @file encode.hpp

File Description:
##  Keys, mouse and paste as a terminal sends them
\**************************************************************/

#ifndef X_TERM_ENCODE_H
    #define X_TERM_ENCODE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../tui/input/Key.hpp"     // x::term::Key, Mouse
    #include "Vt.hpp"                   // x::term::Modes
    #include <string_view>              // std::string_view
    #include <string>                   // std::string

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Input of a terminal widget: the bytes to write to the application, as xterm sends them
_nodiscard std::string encode_key(const x::term::Key& key, const x::term::Modes& modes);
_nodiscard std::string encode_mouse(const x::term::Mouse& mouse, const x::term::Modes& modes); // empty: the application does not want it
_nodiscard std::string encode_paste(std::string_view text, const x::term::Modes& modes); // line ends as Enter, no control character

} // namespace end

#endif /* X_TERM_ENCODE_H */
