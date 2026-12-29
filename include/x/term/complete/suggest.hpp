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
##  @file suggest.hpp

File Description:
##  What can be written next on a command line, from the table and the computer
\**************************************************************/

#ifndef X_TERM_COMPLETE_SUGGEST_H
    #define X_TERM_COMPLETE_SUGGEST_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "Table.hpp"        // x::term::CommandTable, ArgKind
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <functional>       // std::function
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// A command line up to the cursor
struct CommandLine {
    std::vector<std::string> words; // before the word being typed, without their quotes; operators apart
    std::string typed;              // the word being typed, without its quotes, may be empty
    std::filesystem::path folder;   // where it is run, empty: the one of the process
};

struct Suggestion {
    std::string value; // the whole word
    std::string description {};
    x::term::ArgKind kind = x::term::ArgKind::Text; // None: an option, Command: a command or a sub-command
    bool destructive = false;
};

//----------------------------------------------------------------//
/* TYPEDEF */

// The values of a kind which begin with `typed`
using ValueSource = std::function<std::vector<std::string>(x::term::ArgKind, std::string_view, const std::filesystem::path&)>;

//----------------------------------------------------------------//
/* PROTOTYPE */

_nodiscard x::term::CommandLine split_line(std::string_view text, const std::filesystem::path& folder = {});

/*
 * Read from the computer, no program run: files, folders (ending with a slash), commands of PATH, processes, users,
 * groups, variables, signals, hosts, interfaces, units, block devices, git branches. Package, Text, Number: none
*/
_nodiscard std::vector<std::string> live_values(const x::term::ArgKind kind, std::string_view typed,
    const std::filesystem::path& folder);

/*
 * For the word being typed. The command of a line is the one after the last operator, variables and programs which
 * run another one (sudo, env, nohup, timeout, xargs...) passed. A command which is not in the table gets files.
 * Destructive ones last
*/
_nodiscard std::vector<x::term::Suggestion> suggest(const x::term::CommandTable& table, const x::term::CommandLine& line,
    const x::term::ValueSource& values = x::term::live_values);

// What Tab writes: the only one, else what every one begins with; never a destructive flag out of several answers
_nodiscard std::string fill(const std::vector<x::term::Suggestion>& suggestions, std::string_view typed);

} // namespace end

#endif /* X_TERM_COMPLETE_SUGGEST_H */
