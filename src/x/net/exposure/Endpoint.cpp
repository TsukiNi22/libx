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
##  @file Endpoint.cpp

File Description:
##  Ways to reach a host and who each one lets in
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/net/exposure/Endpoint.hpp"
#include <algorithm>
#include <array>

constexpr std::array<std::pair<x::net::Exposing, std::string_view>, 9> names = {{
    {x::net::Exposing::Lan, "lan"},
    {x::net::Exposing::Tailscale, "tailscale"},
    {x::net::Exposing::Upnp, "upnp"},
    {x::net::Exposing::Bore, "bore"},
    {x::net::Exposing::Cloudflared, "cloudflared"},
    {x::net::Exposing::Ngrok, "ngrok"},
    {x::net::Exposing::Manual, "manual"},
    {x::net::Exposing::Ssh, "ssh"},
    {x::net::Exposing::Relay, "relay"},
}};

_nodiscard std::string_view x::net::exposing_name(const x::net::Exposing mode)
{
    for (const auto &[value, name]: names)
        if (value == mode) return name;
    return "lan";
}

_nodiscard std::optional<x::net::Exposing> x::net::exposing_from(std::string_view name)
{
    for (const auto &[value, text]: names)
        if (text == name) return value;
    return std::nullopt;
}

_nodiscard std::string x::net::refusal(const x::net::Exposing mode, const x::net::IpAddress& peer)
{
    const std::string chosen(x::net::exposing_name(mode));

    if (peer.isLoopback()) return ""; // the tunnels connect from there
    if (peer.isTailnet()) {
        if (mode == x::net::Exposing::Tailscale) return "";
        return "came through Tailscale, which is not the chosen exposure (" + chosen + ")";
    }
    if (peer.isLocal()) return "";
    if (mode == x::net::Exposing::Upnp || mode == x::net::Exposing::Manual || mode == x::net::Exposing::Relay) return ""; // the relay connects from its own address
    return "came from the internet, while the exposure is " + chosen + " (no port opened on the router)";
}

_nodiscard static std::string url_of(std::string_view host, const std::uint16_t port)
{
    const bool bracket = host.find(':') != std::string_view::npos;

    return "https://" + (bracket ? "[" + std::string(host) + "]" : std::string(host)) + ":" + std::to_string(port);
}

_nodiscard static x::net::Endpoint tailnet_endpoint(const x::net::Reachability& state)
{
    const x::net::Tailnet& tailnet = state.tailnet;
    const std::string host = tailnet.dns.empty() ? tailnet.ip : tailnet.dns;
    // The browsers warn on a name without certificate: the address then
    const bool named = !tailnet.dns.empty() && (state.certificateName == tailnet.dns || tailnet.ip.empty());

    return {
        "Tailscale",
        "Your devices signed in to the tailnet" + (tailnet.name.empty() ? "" : " " + tailnet.name),
        url_of(named ? host : tailnet.ip, state.port),
        host,
        host != tailnet.ip ? tailnet.ip : "",
        state.port,
        true,
    };
}

_nodiscard std::vector<x::net::Endpoint> x::net::endpoints(const x::net::Reachability& state)
{
    std::vector<x::net::Endpoint> list;

    if (state.relay) list.push_back(*state.relay);
    if (state.mode == x::net::Exposing::Manual && !state.publicHost.empty()) {
        list.push_back({"Internet", "Anyone on the internet, through the port you forwarded on the router", url_of(state.publicHost, state.port), state.publicHost, "", state.port, true});
    }
    if (state.mode == x::net::Exposing::Tailscale && state.tailnet.up && !(state.tailnet.dns.empty() && state.tailnet.ip.empty())) {
        list.push_back(tailnet_endpoint(state));
    }
    for (const x::net::Interface& entry: state.lan) {
        const std::string address = entry.address.text();
        const bool named = !state.mdnsName.empty() && std::find(state.mdnsAddresses.begin(), state.mdnsAddresses.end(), address) != state.mdnsAddresses.end();
        const std::string host = named ? state.mdnsName : address;

        list.push_back({"LAN", "Devices on the same network (" + entry.name + ")", url_of(host, state.port), host, named ? address : "", state.port, true});
    }
    list.push_back({"This PC", "Only this computer", url_of("localhost", state.port), "127.0.0.1", "", state.port, true});
    return list;
}
