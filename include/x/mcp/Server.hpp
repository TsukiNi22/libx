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
##  @file Server.hpp

File Description:
##  MCP server: JSON-RPC 2.0 over lines of a stream
\**************************************************************/

#ifndef X_MCP_SERVER_H
    #define X_MCP_SERVER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "Registry.hpp"                 // x::mcp::Registry, Policy, Call
    #include <x/app/settings/access.hpp>    // x::app::Value
    #include <string_view>                  // std::string_view
    #include <functional>                   // std::function
    #include <optional>                     // std::optional
    #include <istream>                      // std::istream
    #include <ostream>                      // std::ostream
    #include <cstddef>                      // std::size_t
    #include <chrono>                       // std::chrono::seconds
    #include <string>                       // std::string
    #include <mutex>                        // std::mutex

    //----------------------------------------------------------------//
    /* DEFINE */
    #define X_MCP_PROTOCOL "2025-06-18" // when the client gives none
    #define X_MCP_LINE_LIMIT (16 * 1024 * 1024) // bytes of one message

namespace x::mcp { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct ServerInfo {
    std::string name;
    std::string version;
    std::string instructions; // for the model
    std::chrono::seconds heartbeat{60}; // progress of a long call, so the client keeps waiting
    std::size_t maxCalls = 32; // at once
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * initialize, ping, tools/list, tools/call, notifications/cancelled. serve() runs every call in a thread of
 * its own and returns at the end of the input, once the calls (cancelled) are over
*/
class Server {
    private:
        x::mcp::ServerInfo _info;
        x::mcp::Registry& _registry;
        x::mcp::Policy _policy;
        std::function<void(const x::app::Value&)> _write; // while serving
        mutable std::mutex _lock; // policy and writer

        // ---------- Pre-Function -------- //
        _nodiscard x::mcp::Policy policy_(void) const;
        void write_(const x::app::Value& message);

    public:
        // ---------- Pre-Function -------- //
        // One message, one answer (nullopt: a notification). A tools/call runs on the caller with `call`
        _nodiscard std::optional<x::app::Value> handle(const x::app::Value& message, x::mcp::Call call = {});
        int serve(std::istream& input, std::ostream& output); // 0 at the end of the input
        void setPolicy(const x::mcp::Policy& policy); // the client is told to list the tools again
        void toolsChanged(void); // notifications/tools/list_changed

        // ---------- Constructor --------- //
        Server(x::mcp::ServerInfo info, x::mcp::Registry& registry, x::mcp::Policy policy = {}): _info{std::move(info)}, _registry{registry}, _policy{std::move(policy)} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard x::app::Value rpc_error(const x::app::Value& id, const int code, std::string_view message);

} // namespace end

#endif /* X_MCP_SERVER_H */
