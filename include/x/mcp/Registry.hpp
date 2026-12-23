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
##  @file Registry.hpp

File Description:
##  Tools of an MCP server and the permission levels opening them
\**************************************************************/

#ifndef X_MCP_REGISTRY_H
    #define X_MCP_REGISTRY_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "schema.hpp"                   // x::mcp::object_schema
    #include <x/app/settings/access.hpp>    // x::app::Value
    #include <string_view>                  // std::string_view
    #include <functional>                   // std::function
    #include <atomic>                       // std::atomic
    #include <memory>                       // std::shared_ptr
    #include <string>                       // std::string
    #include <vector>                       // std::vector
    #include <mutex>                        // std::mutex
    #include <set>                          // std::set

namespace x::mcp { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Level {
    Read,  // looks only
    Write, // changes data of the application
    Full,  // destroys, runs programs or reaches outside
};

//----------------------------------------------------------------//
/* STRUCT */
struct ToolResult {
    x::app::Value content = x::app::Value::array(); // blocks {"type", ...}
    bool failed = false;

    _nodiscard static x::mcp::ToolResult text(std::string text);
    _nodiscard static x::mcp::ToolResult failure(std::string reason);
};

// One call of a tool
struct Call {
    x::app::Value arguments = x::app::Value::object(); // checked against the schema
    std::shared_ptr<std::atomic<bool>> cancelled = std::make_shared<std::atomic<bool>>(false); // by the client
    std::function<void(const std::string&)> progress; // told to the client when it asked, may be empty
};

struct Tool {
    std::string name; // [a-zA-Z0-9_-], 64 at most
    std::string description;
    x::app::Value schema = x::mcp::object_schema(); // of the arguments
    x::mcp::Level level = x::mcp::Level::Full; // the safe one unless said otherwise
    std::function<x::mcp::ToolResult(const x::mcp::Call&)> handler; // may run on several threads at once
};

// What a client may do: nothing but reading unless said otherwise
struct Policy {
    x::mcp::Level granted = x::mcp::Level::Read;
    std::set<std::string, std::less<>> allowed; // tools opened whatever their level
    std::set<std::string, std::less<>> denied; // tools closed, first

    _nodiscard bool allows(const x::mcp::Tool& tool) const;
};

//----------------------------------------------------------------//
/* CLASS */

// Thread safe: tools may be added while serving
class Registry {
    private:
        std::vector<std::shared_ptr<const x::mcp::Tool>> _tools;
        mutable std::mutex _lock;

        // ---------- Pre-Function -------- //
        _nodiscard std::shared_ptr<const x::mcp::Tool> find_(std::string_view name) const;

    public:
        // ---------- Pre-Function -------- //
        void add(x::mcp::Tool tool); // throws InvalidArgument: bad or used name, no handler
        bool remove(std::string_view name);
        _nodiscard x::app::Value list(const x::mcp::Policy& policy) const; // "tools" of tools/list, the allowed ones only
        // A closed or unknown tool, bad arguments and a handler that throws give a failed result
        _nodiscard x::mcp::ToolResult call(std::string_view name, const x::mcp::Call& call, const x::mcp::Policy& policy) const;
};

} // namespace end

#endif /* X_MCP_REGISTRY_H */
