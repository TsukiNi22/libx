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
##  @file DeviceRegistry.cpp

File Description:
##  Unit tests of DeviceRegistry
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/DeviceRegistry.hpp"
#include "x/testkit/security/checks.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <iterator>
#include <fstream>

/* ------------------------------- DeviceRegistry ------------------------------- */

_nodiscard static x::security::Device device(const std::string& id, const std::string& name)
{
    x::security::Device device;

    device.id = id;
    device.name = name;
    device.secret = std::string(32, 'k');
    device.trusted = true;
    return device;
}

_nodiscard static std::string content(const std::filesystem::path& file)
{
    std::ifstream input(file, std::ios::binary);

    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

TEST(DeviceRegistry, Devices)
{
    x::testkit::Sandbox sandbox;
    x::security::DeviceRegistry registry(sandbox.path("registry"));
    int saves = 0;

    registry.setListener([&saves] {++saves;});
    registry.upsert(device("a", "phone"));
    registry.upsert(device("", "nameless"));
    EXPECT_EQ(registry.devices().size(), 1u);
    EXPECT_EQ(registry.find("a")->name, "phone");
    EXPECT_EQ(registry.find(""), std::nullopt);
    registry.touch("a", "::ffff:10.0.0.2");
    EXPECT_EQ(registry.find("a")->address, "10.0.0.2");
    EXPECT_EQ(registry.find("a")->sessions, 1);
    registry.setTrusted("a", false);
    EXPECT_FALSE(registry.find("a")->trusted);
    EXPECT_TRUE(registry.find("a")->secret.empty());
    registry.remove("a");
    registry.remove("a");
    EXPECT_TRUE(registry.devices().empty());
    EXPECT_EQ(saves, 4);
    EXPECT_TRUE(x::testkit::exposed_files(sandbox.path("registry")).empty());
}

TEST(DeviceRegistry, Bans)
{
    x::testkit::Sandbox sandbox;
    x::security::DeviceRegistry registry(sandbox.path("registry"));

    registry.upsert(device("a", "phone"));
    registry.ban("a", "stolen");
    EXPECT_TRUE(registry.isBanned("a"));
    EXPECT_FALSE(registry.find("a")->trusted);
    EXPECT_TRUE(registry.find("a")->secret.empty());
    EXPECT_EQ(registry.find("a")->banReason, "stolen");
    registry.unban("a");
    EXPECT_FALSE(registry.isBanned("a"));
    EXPECT_FALSE(registry.isBanned("unknown"));
}

TEST(DeviceRegistry, AddressBans)
{
    x::testkit::Sandbox sandbox;
    std::chrono::system_clock::time_point time{std::chrono::seconds(1000)};
    x::security::DeviceRegistry registry(sandbox.path("registry"), [&time] {return time;});

    registry.banAddress("::ffff:10.0.0.1", "flood", std::chrono::seconds(60));
    registry.banAddress("10.0.0.9", "for good", std::chrono::seconds(-1));
    ASSERT_TRUE(registry.addressBan("10.0.0.1"));
    EXPECT_EQ(registry.addressBan("10.0.0.9")->until, 0);
    time += std::chrono::seconds(61);
    EXPECT_FALSE(registry.addressBan("10.0.0.1"));
    EXPECT_TRUE(registry.addressBan("10.0.0.9"));
    registry.unbanAddress("10.0.0.9");
    EXPECT_FALSE(registry.addressBan("10.0.0.9"));
}

TEST(DeviceRegistry, Persisted)
{
    x::testkit::Sandbox sandbox;
    {
        x::security::DeviceRegistry registry(sandbox.path("registry"));

        registry.upsert(device("a", "phone"));
    }
    x::security::DeviceRegistry registry(sandbox.path("registry"));

    registry.load();
    EXPECT_FALSE(registry.wasTampered());
    ASSERT_TRUE(registry.find("a"));
    EXPECT_TRUE(registry.find("a")->trusted);
    EXPECT_EQ(registry.find("a")->secret, std::string(32, 'k'));
}

TEST(DeviceRegistry, TamperedKeepsBansOnly)
{
    x::testkit::Sandbox sandbox;
    x::security::DeviceRegistry registry(sandbox.path("registry"));

    registry.upsert(device("a", "phone"));
    registry.upsert(device("b", "laptop"));
    registry.ban("b", "lost");
    registry.banAddress("10.0.0.1", "flood");

    std::string text = content(registry.file());
    const std::size_t at = text.find("phone");

    ASSERT_NE(at, std::string::npos);
    text.replace(at, 5, "intru");
    std::ofstream(registry.file(), std::ios::binary | std::ios::trunc) << text;
    registry.load();
    EXPECT_TRUE(registry.wasTampered());
    EXPECT_FALSE(registry.find("a"));
    EXPECT_TRUE(registry.isBanned("b"));
    EXPECT_TRUE(registry.addressBan("10.0.0.1"));
    registry.load(); // saved again, signed
    EXPECT_FALSE(registry.wasTampered());
}

TEST(DeviceRegistry, NotJson)
{
    x::testkit::Sandbox sandbox;
    x::security::DeviceRegistry registry(sandbox.path("registry"));

    std::ofstream(registry.file()) << "{ broken";
    registry.load();
    EXPECT_TRUE(registry.wasTampered());
    EXPECT_TRUE(registry.devices().empty());
}

TEST(DeviceRegistry, PlainAddress)
{
    EXPECT_EQ(x::security::plain_address("::ffff:192.168.1.1"), "192.168.1.1");
    EXPECT_EQ(x::security::plain_address("fe80::1"), "fe80::1");
    EXPECT_EQ(x::security::plain_address("::ffff:abcd"), "::ffff:abcd");
}
