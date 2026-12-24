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
##  @file interfaces.cpp

File Description:
##  Network interfaces of the machine
\**************************************************************/

#define _Attribute
#define _Platform
#include <utils/utils.hpp>
#include "x/net/socket/interfaces.hpp"
#include "x/net/platform/system.hpp"
#include "x/app/text.hpp"
#include <algorithm>

// Containers, virtual machines and tunnels: not the local network
_nodiscard static bool is_virtual(std::string_view name)
{
    const std::string text = x::app::lower(name);

    for (const std::string_view prefix: {"docker", "br-", "veth", "virbr", "tailscale", "vethernet"})
        if (text.starts_with(prefix)) return true;
    return false;
}

_nodiscard std::vector<x::net::Interface> x::net::interfaces(void) // xstyle: ignore CPP-SINGLE-STATEMENT (platform call of a private header)
{
    return x::net::platform::interfaces();
}

_nodiscard std::vector<x::net::Interface> x::net::lan_interfaces(const std::vector<x::net::Interface>& all)
{
    std::vector<x::net::Interface> found;

    for (const x::net::Interface& entry: all) {
        if (!entry.address.isV4() || entry.address.isLoopback() || entry.address.isTailnet() || entry.address.isAny()) continue;
        if (is_virtual(entry.name)) continue;
        found.push_back(entry);
    }
    return found;
}

_nodiscard std::optional<x::net::IpAddress> x::net::tailscale_address(const std::vector<x::net::Interface>& all)
{
    for (const x::net::Interface& entry: all) {
        const std::string name = x::app::lower(entry.name);

        // macOS names every tunnel utunN: the address of the tailnet range tells which one it is
        if (entry.address.isV4() && entry.address.isTailnet() && (name.starts_with("tailscale") || name.starts_with("utun"))) return entry.address;
    }
    return std::nullopt;
}
