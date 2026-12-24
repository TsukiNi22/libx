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
##  @file local.hpp

File Description:
##  The MCP server of a running application, on a local socket
\**************************************************************/

#ifndef X_MCP_LOCAL_H
    #define X_MCP_LOCAL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "Server.hpp"       // x::mcp::Server, x::mcp::ServerInfo
    #include <filesystem>       // std::filesystem::path
    #include <optional>         // std::optional
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::mcp { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// An application serving its commands now
struct RunningApp {
    std::string name;
    long long pid = 0;
    std::filesystem::path socket;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * The registry served on a socket of the user while the object lives, one line of JSON per message, several
 * clients at once. The application is then in running_apps()
*/
class LocalService {
    private:
        struct Impl;
        std::unique_ptr<Impl> _impl;

    public:
        // ---------- Constructor --------- //
        // `runtime`: the folder of the runtime files, empty: x::app's one. Throws SocketInit, Write
        LocalService(x::mcp::ServerInfo info, x::mcp::Registry& registry, x::mcp::Policy policy = {}, std::filesystem::path runtime = {});

        // ----------- Destructor --------- //
        ~LocalService();
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Those of this user, files left by a dead program removed
_nodiscard std::vector<x::mcp::RunningApp> running_apps(const std::filesystem::path& runtime = {});

} // namespace end

#endif /* X_MCP_LOCAL_H */
