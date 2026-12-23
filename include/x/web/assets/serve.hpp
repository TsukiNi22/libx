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
##  The files of a web interface on an x::net server
\**************************************************************/

#ifndef X_WEB_SERVE_H
    #define X_WEB_SERVE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "Assets.hpp"               // x::web::Assets
    #include <x/net/http/Server.hpp>    // x::net::Server, x::net::Request, x::net::Response

namespace x::web { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// The answer to a request. The headers of `assets` replace the ones of the server
_nodiscard inline x::net::Response respond(const x::web::Assets& assets, const x::net::Request& request) {return assets.answer(request.method, request.path, request.header("if-none-match"));};
// Every request no route matched is a file of `assets`, which outlive the server
void serve(x::net::Server& server, const x::web::Assets& assets);

} // namespace end

#endif /* X_WEB_SERVE_H */
