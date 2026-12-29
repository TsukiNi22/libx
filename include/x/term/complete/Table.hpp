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
##  @file Table.hpp

File Description:
##  Flags and arguments of the common commands, completion when nothing else proposes
\**************************************************************/

#ifndef X_TERM_COMPLETE_TABLE_H
    #define X_TERM_COMPLETE_TABLE_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <string>           // std::string
    #include <vector>           // std::vector
    #include <map>              // std::map

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* ENUM */

// What an argument is, filled from the computer (live_values)
enum class ArgKind {
    None, // the option takes nothing
    Text,
    Number,
    File,
    Folder,
    Command,
    Pid,
    User,
    Group,
    Service,
    Host,
    Interface,
    Package,
    Signal,
    Device,
    Branch,
    Variable,
};

//----------------------------------------------------------------//
/* STRUCT */
struct CommandOption {
    std::vector<std::string> names; // "-r", "--recursive"
    x::term::ArgKind value = x::term::ArgKind::None;
    bool optional = false;    // the value may be left out
    bool destructive = false; // removes or overwrites: shown as such, never first
    std::string description;
};

struct Subcommand {
    std::string name;
    std::vector<x::term::ArgKind> arguments;
    bool repeats = false; // the last argument may be given again
    bool destructive = false;
    std::string description;
};

struct CommandSpec {
    std::string name; // "rm", "git commit"
    std::string description;
    std::vector<x::term::CommandOption> options;
    std::vector<x::term::Subcommand> subcommands;
    std::vector<x::term::ArgKind> arguments;
    bool repeats = false;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * The table, read from text (docs/dev/COMPLETION.md):
 *   [command] description
 *   -s --long=kind | description     an option, "!" before it: destructive
 *   > word kind... | description     a sub-command
 *   = kind...                        the arguments
*/
class CommandTable {
    private:
        std::map<std::string, x::term::CommandSpec, std::less<>> _commands;

    public:
        // ---------- Pre-Function -------- //
        // A command given again is added to. Throws Parser with the line
        void parse(std::string_view text, const std::string& source = "table");

        _nodiscard const x::term::CommandSpec* find(std::string_view name) const; // nullptr: not in the table
        _nodiscard std::vector<std::string> names(void) const; // the commands, without "git commit" and the like
};

//----------------------------------------------------------------//
/* PROTOTYPE */

// The table of libx: the commands of a default Linux
_nodiscard const x::term::CommandTable& common_commands(void);

} // namespace end

#endif /* X_TERM_COMPLETE_TABLE_H */
