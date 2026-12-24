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
##  @file AppCommands.cpp

File Description:
##  The commands of an application, written once: MCP server, palette, --help
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/mcp/AppCommands.hpp"
#include <algorithm>
#include <cctype>

_nodiscard static bool valid_name(std::string_view name)
{
    return !name.empty() && name.size() <= 64 && std::all_of(name.begin(), name.end(), [](const char c) {
        return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-';
    });
}

void x::mcp::AppCommands::add(x::mcp::AppCommand command)
{
    if (!valid_name(command.name))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Bad command name: " + command.name);
    if (this->find(command.name))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Command name already used: " + command.name);
    if (!command.run)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Command that does nothing: " + command.name);
    this->_commands.push_back(std::move(command));
}

_nodiscard const x::mcp::AppCommand* x::mcp::AppCommands::find(std::string_view name) const
{
    for (const x::mcp::AppCommand& command: this->_commands) {
        if (command.name == name) return &command;
    }
    return nullptr;
}

_nodiscard x::app::Value x::mcp::AppCommands::run(std::string_view name, const x::app::Value& arguments) const
{
    const x::mcp::AppCommand* command = this->find(name);

    if (!command)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Unknown command: " + std::string(name));

    // No argument at all is an empty list of arguments
    const x::app::Value given = arguments.is_null() ? x::app::Value::object() : arguments;
    const std::optional<std::string> wrong = x::mcp::check_arguments(command->input, given);

    if (wrong)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Bad arguments of " + command->name + ": " + *wrong);
    return command->run(given);
}

void x::mcp::AppCommands::expose(x::mcp::Registry& registry) const
{
    for (const x::mcp::AppCommand& command: this->_commands) {
        x::mcp::Tool tool;

        tool.name = command.name;
        tool.description = command.help.empty() ? command.title : command.help;
        tool.schema = command.input;
        tool.level = command.risk;
        // A copy: the tool stays usable without this list; the registry turns a throw into a failure
        tool.handler = [run = command.run](const x::mcp::Call& call) {
            return x::mcp::ToolResult::text(run(call.arguments).dump(-1, ' ', false, x::app::Value::error_handler_t::replace));
        };
        registry.add(std::move(tool));
    }
}

_nodiscard std::string x::mcp::AppCommands::help(void) const
{
    std::size_t width = 0;
    std::string text;

    for (const x::mcp::AppCommand& command: this->_commands)
        width = std::max(width, command.name.size());

    for (const x::mcp::AppCommand& command: this->_commands) {
        std::string line = command.help.empty() ? command.title : command.help;

        std::replace(line.begin(), line.end(), '\n', ' ');
        text += "  " + command.name + std::string(width - command.name.size() + 2, ' ') + line + "\n";
    }
    return text;
}
