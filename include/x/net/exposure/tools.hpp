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
##  @file tools.hpp

File Description:
##  Command lines of the exposure tools and reading of their outputs
\**************************************************************/

#ifndef X_NET_TOOLS_H
    #define X_NET_TOOLS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "Endpoint.hpp"     // x::net::Exposing, Endpoint
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <cstdint>          // std::uint16_t
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::net { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct ToolLine {
    std::string program;
    std::vector<std::string> args;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// nullopt: the mode needs no program. app: description of the router mapping
_nodiscard std::optional<x::net::ToolLine> tool_line(const x::net::Exposing mode, const std::uint16_t port, std::string_view app);
// Public endpoint found in the output so far, nullopt: not there yet
_nodiscard std::optional<x::net::Endpoint> tool_endpoint(const x::net::Exposing mode, std::string_view output, const std::uint16_t port);
_nodiscard std::string tool_status(const x::net::Exposing mode, const std::uint16_t port); // once the endpoint is there

} // namespace end

#endif /* X_NET_TOOLS_H */
