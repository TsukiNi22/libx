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
##  @file Privilege.hpp

File Description:
##  One shown action run as root or administrator
\**************************************************************/

#ifndef X_APP_PRIVILEGE_H
    #define X_APP_PRIVILEGE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <functional>       // std::function
    #include <optional>         // std::optional
    #include <string>           // std::string
    #include <vector>           // std::vector

/*
 * The interface never runs as root: one action, shown to the user with its exact command line, is run
 * with the rights of root / administrator. No shell is involved
*/
namespace x::app { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Elevation {
    None,    // the program is already root / administrator
    Askpass, // sudo -A: the password window named by SUDO_ASKPASS
    Pkexec,  // the password window of polkit
    Sudo,    // the password asked in the terminal
    Uac,     // Windows
    SudoNoPrompt, // sudo -n: only what a rule of the system allows without a password, never asks and never falls back
};

//----------------------------------------------------------------//
/* STRUCT */
struct PrivilegedResult {
    int code = -1; // of the action, -1: killed or not run
    bool refused = false; // the password refused or the window closed
    std::string output; // standard and error outputs, their end when long (none with Uac)
};

//----------------------------------------------------------------//
/* TYPEDEF */
using OutputLine = std::function<void(std::string_view)>;

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard bool is_elevated(void); // already root / administrator
_nodiscard std::optional<x::app::Elevation> find_elevation(void); // nullopt: no way to ask here. Never SudoNoPrompt

// What is run: the program by its absolute path, after the elevation tool.
// Throws InvalidArgument: no command, a control character in a word, program not found
_nodiscard std::vector<std::string> privileged_command(const std::vector<std::string>& action, const x::app::Elevation elevation);
_nodiscard std::string shown_command(const std::vector<std::string>& command); // one line, words quoted as a shell would

// Waits for the end of the action, `line` gets its output as it comes
_nodiscard x::app::PrivilegedResult run_privileged(const std::vector<std::string>& action, const x::app::Elevation elevation, const x::app::OutputLine& line = {});

} // namespace end

#endif /* X_APP_PRIVILEGE_H */
