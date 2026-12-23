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
##  @file common.hpp

File Description:
##  Command line options shared by the applications
\**************************************************************/

#ifndef X_APP_COMMON_H
    #define X_APP_COMMON_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #define _Arguments
    #include <utils/utils.hpp>  // _nodiscard, utils::arguments::ArgParser, ParsedUsages
    #include <string>           // std::string

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* ENUM */

// The flags every application names the same way
enum class CommonFlag: unsigned int {
    Tty        = 1 << 0, // -t, --tty
    Gui        = 1 << 1, // -g, --gui
    Web        = 1 << 2, // --web
    Json       = 1 << 3, // --json
    Doctor     = 1 << 4, // --doctor
    Completion = 1 << 5, // --completion <bash|zsh|fish>
    Version    = 1 << 6, // -V, --version
};

enum class Interface {
    Auto, // not asked
    Tty,
    Gui,
    Web,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Common {
    x::app::Interface interface = x::app::Interface::Auto; // the last one given
    bool json = false;
    bool doctor = false;
    bool version = false;
    std::string completion; // shell asked, empty: none
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard inline x::app::CommonFlag operator|(const x::app::CommonFlag a, const x::app::CommonFlag b) {return static_cast<x::app::CommonFlag>(static_cast<unsigned int>(a) | static_cast<unsigned int>(b));};

// A flag the application already has (same id or name) is left to it; a short letter already used is not taken
void add_common_flags(utils::arguments::ArgParser& parser, const x::app::CommonFlag flags);
_nodiscard x::app::Common read_common(const utils::arguments::ParsedUsages& parsed);

} // namespace end

#endif /* X_APP_COMMON_H */
