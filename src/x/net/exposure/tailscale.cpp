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
##  @file tailscale.cpp

File Description:
##  State of Tailscale, read from its command line
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/net/exposure/tailscale.hpp"
#include "x/net/socket/IpAddress.hpp"
#include "x/app/settings/access.hpp"
#include <algorithm>

_nodiscard static x::app::Value member(const x::app::Value& object, const char* key)
{
    if (!object.is_object()) return x::app::Value();

    const auto it = object.find(key);

    return it != object.end() ? *it : x::app::Value();
}

_nodiscard x::net::Tailnet x::net::parse_tailnet(std::string_view json)
{
    const x::app::Value status = x::app::Value::parse(json, nullptr, false);
    x::net::Tailnet tailnet;

    if (!status.is_object()) return tailnet;
    tailnet.up = x::app::string_member(status, "BackendState") == "Running";

    const x::app::Value current = member(status, "CurrentTailnet");
    const x::app::Value self = member(status, "Self");
    const x::app::Value magic = member(current, "MagicDNSEnabled");

    tailnet.name = x::app::string_member(current, "Name");
    if (!magic.is_boolean() || magic.get<bool>()) {
        tailnet.dns = x::app::string_member(self, "DNSName");
        while (tailnet.dns.ends_with('.')) tailnet.dns.pop_back();
    }

    const x::app::Value addresses = member(self, "TailscaleIPs");

    if (addresses.is_array()) {
        for (const x::app::Value& value: addresses) {
            const std::optional<x::net::IpAddress> address = value.is_string() ? x::net::IpAddress::parse(value.get<std::string>()) : std::nullopt;

            if (!address || !address->isV4()) continue;
            tailnet.ip = address->text();
            break;
        }
    }

    const x::app::Value domains = member(status, "CertDomains");

    if (domains.is_array() && !tailnet.dns.empty()) {
        tailnet.https = std::any_of(domains.begin(), domains.end(), [&](const x::app::Value& domain) {return domain.is_string() && domain.get<std::string>() == tailnet.dns;});
    }
    return tailnet;
}

_nodiscard std::string x::net::tailnet_status(const x::net::Tailnet& tailnet, std::string_view certificateName, std::string_view certificateError)
{
    if (!tailnet.up) return "Tailscale is not connected on this PC (run: tailscale up): LAN only for now";

    std::string status = "Tailscale: reachable by the devices of " + (tailnet.name.empty() ? "your tailnet" : tailnet.name) + ", and on the LAN";

    if (tailnet.dns.empty()) status += ". MagicDNS is off: the browsers use the address";
    else if (!tailnet.https) status += ". Browsers use the address: enable HTTPS in the Tailscale admin console (DNS page) to use " + tailnet.dns;
    else if (certificateName.empty() && !certificateError.empty()) status += ". Browsers use the address: " + std::string(certificateError);
    return status;
}

_nodiscard std::string x::net::certificate_error(std::string_view output)
{
    if (output.find("Access denied") != std::string_view::npos || output.find("permission") != std::string_view::npos) {
        return "tailscale cert needs the operator right (once, as root: tailscale set --operator=$USER)";
    }

    const std::string_view line = output.substr(0, output.find('\n'));

    return "tailscale cert failed (" + std::string(line.substr(0, 160)) + ")";
}
