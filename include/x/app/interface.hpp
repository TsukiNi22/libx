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
##  @file interface.hpp

File Description:
##  Which interface a program opens when nothing says it
\**************************************************************/

#ifndef X_APP_INTERFACE_H
    #define X_APP_INTERFACE_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #define _Arguments
    #include <utils/utils.hpp>  // _nodiscard
    #include "cli/common.hpp"   // x::app::Interface
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <string>           // std::string

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* DEFINE */

// Key of the setting every application has, its choices: auto (default), tty, gui
inline constexpr std::string_view INTERFACE_KEY = "interface";

// The same words in every --help, README and settings page
inline constexpr std::string_view INTERFACE_HELP = "Without --tty or --gui: the terminal interface from a terminal, the window from an icon or a menu (setting interface: auto, tty, gui)";

//----------------------------------------------------------------//
/* STRUCT */

// How the program was started
struct Launch {
    bool terminal = false; // a person types in a terminal: standard input and output are one
    bool display = false;  // a window can be shown
};

// The interfaces which are built and able to start
struct Usable {
    bool tty = true;
    bool gui = true;
    bool web = false;
};

struct Chosen {
    std::optional<x::app::Interface> interface; // nullopt: nothing interactive, short help and a failure
    std::string notice; // one line for the standard error, empty: nothing to say
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// Of this process. Windows: a console of its own (icon, shortcut) is not a terminal
_nodiscard x::app::Launch process_launch(void);

// "auto", "tty", "gui" or "web"
_nodiscard std::optional<x::app::Interface> interface_named(std::string_view name);
_nodiscard std::string_view interface_name(const x::app::Interface interface);

/*
 * `asked` (flag or command) wins over `setting`, which wins over the way the program was started:
 *   from a terminal: Tty. From an icon or a menu: Gui. No display: Tty. Neither terminal nor display: nothing.
 * An interface which cannot start gives the other one, said in `notice`
 *
 *   const x::app::Chosen chosen = x::app::choose_interface(common.interface,
 *       x::app::interface_named(settings.get(x::app::INTERFACE_KEY, "auto")).value_or(x::app::Interface::Auto),
 *       x::app::process_launch(), {.gui = HAS_QT});
*/
_nodiscard x::app::Chosen choose_interface(const x::app::Interface asked, const x::app::Interface setting,
    const x::app::Launch& launch, const x::app::Usable& usable = {});

} // namespace end

#endif /* X_APP_INTERFACE_H */
