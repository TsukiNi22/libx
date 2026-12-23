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
##  @file serve.hpp

File Description:
##  Serving until the program is asked to stop
\**************************************************************/

#ifndef X_NET_SERVE_H
    #define X_NET_SERVE_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _cold
    #include "Server.hpp"                   // x::net::Server, ServerOptions, Loop
    #include <x/security/tls/Context.hpp>   // x::security::Context
    #include <functional>                   // std::function
    #include <chrono>                       // std::chrono::milliseconds
    #include <memory>                       // std::shared_ptr

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * Listens, starts the loop, calls `started`, then `tick` every `period` on the calling thread until the program
 * is asked to stop (x::app::catch_stop: Ctrl+C, SIGTERM, x::app::request_stop), and stops the server and the
 * loop. Routes are set before. Throws what listen() throws
*/
_cold void serve_until_signal(x::net::Loop& loop, x::net::Server& server, const x::net::ServerOptions& options,
    const std::function<void(void)>& started = {}, std::shared_ptr<x::security::Context> tls = nullptr,
    const std::function<void(void)>& tick = {}, const std::chrono::milliseconds period = std::chrono::milliseconds(200));

} // namespace end

#endif /* X_NET_SERVE_H */
