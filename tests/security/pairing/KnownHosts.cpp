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
##  @file KnownHosts.cpp

File Description:
##  Unit tests of KnownHosts
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/pairing/KnownHosts.hpp"
#include "x/testkit/security/checks.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <iterator>
#include <fstream>

/* ------------------------------- KnownHosts ------------------------------- */

TEST(KnownHosts, RememberAndForget)
{
    x::testkit::Sandbox sandbox;
    x::security::KnownHosts hosts(sandbox.path("hosts.json"));
    const std::string key = x::security::KnownHosts::key("host.local", 47801);
    x::security::KnownHost host;

    EXPECT_EQ(key, "host.local:47801");
    EXPECT_EQ(hosts.find(key), std::nullopt);
    EXPECT_TRUE(hosts.keys().empty());
    host.name = "desk";
    host.fingerprint = x::security::to_hex("print");
    host.secret = "aa";
    hosts.remember(key, host);
    EXPECT_TRUE(x::testkit::exposed_files(sandbox.path("hosts.json")).empty());
    hosts.remember(key, {.name = "", .fingerprint = "", .device = "id", .secret = "", .last = 5});

    const std::optional<x::security::KnownHost> found = hosts.find(key);

    ASSERT_TRUE(found);
    EXPECT_EQ(found->name, "desk"); // empty fields keep the stored ones
    EXPECT_EQ(found->secret, "aa");
    EXPECT_EQ(found->device, "id");
    EXPECT_EQ(found->last, 5);
    EXPECT_EQ(hosts.keys(), std::vector<std::string>{key});
    hosts.forget(key);
    hosts.forget(key);
    EXPECT_EQ(hosts.find(key), std::nullopt);
}

TEST(KnownHosts, Pin)
{
    x::testkit::Sandbox sandbox;
    x::security::KnownHosts hosts(sandbox.path("hosts.json"));
    x::security::KnownHost host;

    EXPECT_EQ(hosts.pin("h:1", "print"), x::security::Pin::Unknown);
    host.fingerprint = x::security::to_hex("print");
    hosts.remember("h:1", host);
    EXPECT_EQ(hosts.pin("h:1", "print"), x::security::Pin::Match);
    EXPECT_EQ(hosts.pin("h:1", "other"), x::security::Pin::Mismatch);
    EXPECT_EQ(hosts.pin("h:1", ""), x::security::Pin::Mismatch);
}

TEST(KnownHosts, UnknownKeysKept)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path("hosts.json");
    x::security::KnownHosts hosts(file);
    x::security::KnownHost host;

    std::ofstream(file) << R"({"h:1": {"mine": true}})";
    host.name = "desk";
    hosts.remember("h:1", host);

    std::ifstream input(file);
    const std::string text{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};

    EXPECT_NE(text.find("mine"), std::string::npos);
}

TEST(KnownHosts, BrokenFile)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path("hosts.json");

    std::ofstream(file) << "[1, 2";
    EXPECT_TRUE(x::security::KnownHosts(file).keys().empty());
}
