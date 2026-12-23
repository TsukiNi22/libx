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
##  Unit tests of tailscale
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/net/exposure/tailscale.hpp"
#include <gtest/gtest.h>

/* ------------------------------- tailscale ------------------------------- */

constexpr const char* running = R"({"BackendState":"Running","CurrentTailnet":{"Name":"me@example.com","MagicDNSEnabled":true},
    "Self":{"DNSName":"pc.tail.ts.net.","TailscaleIPs":["fd7a:115c:a1e0::1","100.100.1.1"]},"CertDomains":["pc.tail.ts.net"]})";

TEST(tailscale, Parsed)
{
    const x::net::Tailnet tailnet = x::net::parse_tailnet(running);

    EXPECT_TRUE(tailnet.up);
    EXPECT_EQ(tailnet.dns, "pc.tail.ts.net");
    EXPECT_EQ(tailnet.ip, "100.100.1.1");
    EXPECT_EQ(tailnet.name, "me@example.com");
    EXPECT_TRUE(tailnet.https);
}

TEST(tailscale, Broken)
{
    for (const char* json: {"", "{", "[]", R"({"BackendState":"Stopped"})", R"({"BackendState":1,"Self":[]})"})
        EXPECT_FALSE(x::net::parse_tailnet(json).up) << json;

    const x::net::Tailnet hidden = x::net::parse_tailnet(R"({"BackendState":"Running","CurrentTailnet":{"MagicDNSEnabled":false},"Self":{"DNSName":"pc."}})");

    EXPECT_TRUE(hidden.dns.empty());
    EXPECT_FALSE(hidden.https);
}

TEST(tailscale, Status)
{
    x::net::Tailnet tailnet;

    EXPECT_NE(x::net::tailnet_status(tailnet, "", "").find("tailscale up"), std::string::npos);
    tailnet.up = true;
    EXPECT_NE(x::net::tailnet_status(tailnet, "", "").find("MagicDNS is off"), std::string::npos);
    tailnet.dns = "pc.tail.ts.net";
    EXPECT_NE(x::net::tailnet_status(tailnet, "", "").find("enable HTTPS"), std::string::npos);
    tailnet.https = true;
    EXPECT_NE(x::net::tailnet_status(tailnet, "", "no right").find("no right"), std::string::npos);
    EXPECT_EQ(x::net::tailnet_status(tailnet, "pc.tail.ts.net", "").find("Browsers"), std::string::npos);
}

TEST(tailscale, CertificateError)
{
    EXPECT_NE(x::net::certificate_error("Access denied: cert access").find("--operator"), std::string::npos);
    EXPECT_EQ(x::net::certificate_error("timeout\nmore"), "tailscale cert failed (timeout)");
}
