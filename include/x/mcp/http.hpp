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
##  @file http.hpp

File Description:
##  MCP over HTTP: one JSON-RPC message per POST, behind a token
\**************************************************************/

#ifndef X_MCP_HTTP_H
    #define X_MCP_HTTP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "Server.hpp"               // x::mcp::Server
    #include <x/net/http/Server.hpp>    // x::net::Handler
    #include <string>                   // std::string

namespace x::mcp { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
/*
 * Route it on POST: server.route("POST", "/mcp", x::mcp::http_handler(mcp, token))
 *  - "Authorization: Bearer <token>" required (401), an empty token refuses everything
 *  - a browser Origin other than loopback is refused (403)
 *  - the call runs on the loop of the HTTP server: for quick tools
*/
_nodiscard x::net::Handler http_handler(x::mcp::Server& server, std::string token);

} // namespace end

#endif /* X_MCP_HTTP_H */
