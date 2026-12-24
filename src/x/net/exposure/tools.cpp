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
##  @file tools.cpp

File Description:
##  Command lines of the exposure tools and reading of their outputs
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/net/exposure/tools.hpp"
#include <charconv>
#include <regex>

_nodiscard std::optional<x::net::ToolLine> x::net::tool_line(const x::net::Exposing mode, const std::uint16_t port, std::string_view app)
{
    const std::string number = std::to_string(port);

    switch (mode) {
        case x::net::Exposing::Upnp: return x::net::ToolLine{"upnpc", {"-e", std::string(app), "-r", number, "TCP", number, "UDP"}};
        case x::net::Exposing::Bore: return x::net::ToolLine{"bore", {"local", number, "--to", "bore.pub"}};
        case x::net::Exposing::Cloudflared: return x::net::ToolLine{"cloudflared", {"tunnel", "--no-autoupdate", "--url", "https://localhost:" + number, "--no-tls-verify"}};
        case x::net::Exposing::Ngrok: return x::net::ToolLine{"ngrok", {"tcp", number, "--log", "stdout", "--log-format", "logfmt"}};
        default: return std::nullopt; // Ssh included: its line needs the host, Exposure builds it
    }
}

_nodiscard static x::net::Endpoint relay(std::string label, std::string reach, std::string url, std::string host, const std::uint16_t port, const bool endToEnd)
{
    return {std::move(label), std::move(reach), std::move(url), std::move(host), "", port, endToEnd};
}

// "host:port" of a tcp relay
_nodiscard static std::optional<x::net::Endpoint> tcp_relay(const std::string& output, const char* pattern, const std::string& label, const std::string& reach)
{
    std::smatch match;

    if (!std::regex_search(output, match, std::regex(pattern))) return std::nullopt;

    const std::string host = match[1];
    const std::string text = match[2];
    std::uint16_t port = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), port);

    if (error != std::errc() || end != text.data() + text.size() || port == 0) return std::nullopt;
    return relay(label, reach, "https://" + host + ":" + text, host, port, true);
}

_nodiscard std::optional<x::net::Endpoint> x::net::tool_endpoint(const x::net::Exposing mode, std::string_view output, const std::uint16_t port)
{
    const std::string text(output);
    std::smatch match;

    switch (mode) {
        case x::net::Exposing::Upnp: {
            if (!std::regex_search(text, match, std::regex(R"(ExternalIPAddress\s*=\s*([0-9.]+))"))) return std::nullopt;

            const std::string host = match[1];

            return relay("Internet", "Anyone on the internet, through the port opened on the router", "https://" + host + ":" + std::to_string(port), host, port, true);
        }
        case x::net::Exposing::Bore:
            return tcp_relay(text, R"(listening at ([\w.\-]+):(\d+))", "bore.pub", "Anyone on the internet, through the bore.pub relay (it cannot read the traffic)");
        case x::net::Exposing::Ngrok:
            return tcp_relay(text, R"(url=tcp://([\w.\-]+):(\d+))", "ngrok", "Anyone on the internet, through the ngrok relay (it cannot read the traffic)");
        case x::net::Exposing::Cloudflared: {
            if (!std::regex_search(text, match, std::regex(R"(https://([\w\-]+\.trycloudflare\.com))"))) return std::nullopt;

            const std::string host = match[1];

            return relay("Cloudflare", "Anyone on the internet, through Cloudflare (the relay can read the traffic)", "https://" + host, host, 443, false);
        }
        case x::net::Exposing::Ssh: {
            if (text.find("remote forward success") == std::string::npos) return std::nullopt;

            const std::regex pattern(R"(Authenticating to (\S+):\d+ as )");
            std::string host;

            // The last one: a jump host authenticates first
            for (std::sregex_iterator it(text.begin(), text.end(), pattern), end; it != end; ++it) host = (*it)[1];
            if (host.empty()) return std::nullopt;

            const std::string bracketed = host.find(':') == std::string::npos ? host : "[" + host + "]";

            return relay("SSH", "Anyone who reaches " + host + ", through your ssh tunnel", "https://" + bracketed + ":" + std::to_string(port), host, port, true);
        }
        default: return std::nullopt;
    }
}

_nodiscard std::string x::net::tool_status(const x::net::Exposing mode, const std::uint16_t port)
{
    switch (mode) {
        case x::net::Exposing::Upnp: return "Port " + std::to_string(port) + " opened on the router";
        case x::net::Exposing::Bore: return "Tunnel bore.pub up (TLS end to end)";
        case x::net::Exposing::Cloudflared: return "Tunnel trycloudflare.com up (the relay terminates TLS)";
        case x::net::Exposing::Ngrok: return "Tunnel ngrok up (TLS end to end)";
        case x::net::Exposing::Ssh: return "Tunnel ssh up (TLS end to end; the host must allow GatewayPorts)";
        default: return "";
    }
}
