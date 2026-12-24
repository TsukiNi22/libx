/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file AppCommands.hpp

File Description:
##  The commands of an application, written once: MCP server, palette, --help
\**************************************************************/

#ifndef X_MCP_APPCOMMANDS_H
    #define X_MCP_APPCOMMANDS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "Registry.hpp"                 // x::mcp::Registry, x::mcp::Level
    #include "schema.hpp"                   // x::mcp::object_schema
    #include <x/app/settings/Document.hpp>  // x::app::Value
    #include <string_view>                  // std::string_view
    #include <functional>                   // std::function
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace x::mcp { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct AppCommand {
    std::string name; // [a-zA-Z0-9_-], 64 at most
    std::string title; // in a palette
    std::string help; // one line, for a person and for the model
    x::app::Value input = x::mcp::object_schema(); // of the arguments
    x::mcp::Level risk = x::mcp::Level::Full;
    std::function<x::app::Value(const x::app::Value&)> run; // a libutils or std exception is the failure told
};

//----------------------------------------------------------------//
/* CLASS */

// Registered once at the start of the application, then read
class AppCommands {
    private:
        std::vector<x::mcp::AppCommand> _commands;

    public:
        // ---------- Pre-Function -------- //
        void add(x::mcp::AppCommand command); // throws InvalidArgument: bad or used name, no run
        _nodiscard const x::mcp::AppCommand* find(std::string_view name) const; // nullptr: unknown
        _nodiscard x::app::Value run(std::string_view name, const x::app::Value& arguments) const; // throws InvalidArgument: unknown, bad arguments
        void expose(x::mcp::Registry& registry) const; // one tool per command, its answer as JSON text
        _nodiscard std::string help(void) const; // one line per command, for --help

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::vector<x::mcp::AppCommand>& list(void) const {return this->_commands;};
};

} // namespace end

#endif /* X_MCP_APPCOMMANDS_H */
