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
##  @file Registry.cpp

File Description:
##  Tools of an MCP server and the permission levels opening them
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/mcp/Registry.hpp"
#include <algorithm>
#include <cctype>

_nodiscard static bool valid_name(std::string_view name)
{
    return !name.empty() && name.size() <= 64 && std::all_of(name.begin(), name.end(), [](const char c) {
        return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-';
    });
}

_nodiscard x::mcp::ToolResult x::mcp::ToolResult::text(std::string text)
{
    return {x::app::Value::array({{{"type", "text"}, {"text", std::move(text)}}}), false};
}

_nodiscard x::mcp::ToolResult x::mcp::ToolResult::failure(std::string reason)
{
    x::mcp::ToolResult result = x::mcp::ToolResult::text("failed: " + reason);

    result.failed = true;
    return result;
}

_nodiscard bool x::mcp::Policy::allows(const x::mcp::Tool& tool) const
{
    if (this->denied.contains(tool.name)) return false;
    return this->allowed.contains(tool.name) || tool.level <= this->granted;
}

_nodiscard std::shared_ptr<const x::mcp::Tool> x::mcp::Registry::find_(std::string_view name) const
{
    for (const std::shared_ptr<const x::mcp::Tool>& tool: this->_tools) {
        if (tool->name == name) return tool;
    }
    return nullptr;
}

void x::mcp::Registry::add(x::mcp::Tool tool)
{
    if (!valid_name(tool.name)) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Bad tool name: " + tool.name);
    if (!tool.handler) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Tool without handler: " + tool.name);

    const std::lock_guard lock(this->_lock);

    if (this->find_(tool.name)) throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Tool name already used: " + tool.name);
    this->_tools.push_back(std::make_shared<const x::mcp::Tool>(std::move(tool)));
}

bool x::mcp::Registry::remove(std::string_view name)
{
    const std::lock_guard lock(this->_lock);

    return std::erase_if(this->_tools, [name](const std::shared_ptr<const x::mcp::Tool>& tool) {return tool->name == name;}) != 0;
}

_nodiscard x::app::Value x::mcp::Registry::list(const x::mcp::Policy& policy) const
{
    x::app::Value tools = x::app::Value::array();
    const std::lock_guard lock(this->_lock);

    for (const std::shared_ptr<const x::mcp::Tool>& tool: this->_tools) {
        if (!policy.allows(*tool)) continue;
        tools.push_back({
            {"name", tool->name},
            {"description", tool->description},
            {"inputSchema", tool->schema},
            {"annotations", {{"readOnlyHint", tool->level == x::mcp::Level::Read}, {"destructiveHint", tool->level == x::mcp::Level::Full}}},
        });
    }
    return tools;
}

_nodiscard x::mcp::ToolResult x::mcp::Registry::call(std::string_view name, const x::mcp::Call& call, const x::mcp::Policy& policy) const
{
    std::shared_ptr<const x::mcp::Tool> tool;

    {
        const std::lock_guard lock(this->_lock);

        tool = this->find_(name);
    }
    if (!tool) return x::mcp::ToolResult::failure("unknown tool: " + std::string(name));
    if (!policy.allows(*tool)) return x::mcp::ToolResult::failure("tool not allowed: " + tool->name);

    const std::optional<std::string> error = x::mcp::check_arguments(tool->schema, call.arguments);

    if (error) return x::mcp::ToolResult::failure(*error);

    try {
        return tool->handler(call);
    } catch (const std::exception& e) {
        return x::mcp::ToolResult::failure(e.what()); // utils::exception::IException included
    } catch (...) {
        return x::mcp::ToolResult::failure("the tool failed");
    }
}
