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
##  @file http.cpp

File Description:
##  MCP over HTTP: one JSON-RPC message per POST, behind a token
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/hash.hpp"
#include "x/mcp/http.hpp"
#include <algorithm>
#include <cctype>

// http(s)://<loopback host>[:port], "null" and every other origin are refused
_nodiscard static bool loopback_origin(std::string_view origin)
{
    if (origin.starts_with("http://")) origin.remove_prefix(7);
    else if (origin.starts_with("https://")) origin.remove_prefix(8);
    else return false;

    for (const std::string_view host: {std::string_view("127.0.0.1"), std::string_view("localhost"), std::string_view("[::1]")}) {
        if (!origin.starts_with(host)) continue;

        const std::string_view port = origin.substr(host.size());

        if (port.empty()) return true;
        return port.size() > 1 && port.front() == ':' && std::all_of(port.begin() + 1, port.end(), [](const char c) {
            return std::isdigit(static_cast<unsigned char>(c)) != 0;
        });
    }
    return false;
}

_nodiscard x::net::Handler x::mcp::http_handler(x::mcp::Server& server, std::string token)
{
    return [&server, token = std::move(token)](const x::net::Request& request) {
        const std::string_view authorization = request.header("authorization");
        const std::string_view origin = request.header("origin");

        if (!origin.empty() && !loopback_origin(origin)) return x::net::Response::error(403);
        if (!authorization.starts_with("Bearer ") || !x::security::constant_equal(authorization.substr(7), token)) {
            x::net::Response refused = x::net::Response::error(401);

            refused.headers.emplace_back("WWW-Authenticate", "Bearer");
            return refused;
        }

        const x::app::Value message = x::app::Value::parse(request.body, nullptr, false);

        if (message.is_discarded()) return x::net::Response::json(x::mcp::rpc_error(nullptr, -32700, "parse error"), 400);

        const std::optional<x::app::Value> answer = server.handle(message);

        if (!answer) return x::net::Response::text(202, "");
        return x::net::Response::json(*answer);
    };
}
