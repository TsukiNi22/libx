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
##  @file Exposure.cpp

File Description:
##  Unit tests of Exposure
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/net/exposure/Exposure.hpp"
#include "x/testkit/net/fake.hpp"
#include <gtest/gtest.h>
#include <atomic>

/* ------------------------------- Exposure ------------------------------- */

class ExposureTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        x::net::Loop _loop;

        void SetUp(void) override
        {
            #ifdef _WIN32
                GTEST_SKIP() << "POSIX fake programs";
            #endif
            // Nothing of the machine: no resolver, no tailnet, no tunnel
            x::testkit::fake_program(this->_sandbox, "getent", "exit 2");
            x::testkit::fake_program(this->_sandbox, "tailscale", "exit 1");
            this->_loop.start();
        }

        _nodiscard x::net::ExposureOptions options(const x::net::Exposing mode) const
        {
            x::net::ExposureOptions options;

            options.app = "xtest";
            options.mode = mode;
            options.port = 47800;
            options.data = this->_sandbox.path("data");
            return options;
        }
};

TEST_F(ExposureTest, Lan)
{
    x::net::Exposure exposure(this->_loop);
    std::atomic<int> changes = 0;

    exposure.onChanged([&changes] {++changes;});
    exposure.start(this->options(x::net::Exposing::Lan));
    EXPECT_NE(exposure.status().find("LAN only"), std::string::npos);
    ASSERT_FALSE(exposure.endpoints().empty());
    EXPECT_EQ(exposure.endpoints().back().label, "This PC");
    EXPECT_GE(changes, 1);
    EXPECT_NE(exposure.refusalOf(x::net::IpAddress::parse("203.0.113.1").value_or(x::net::IpAddress{})), "");
    EXPECT_FALSE(exposure.certificate().has_value());
    exposure.stop();
    EXPECT_TRUE(exposure.endpoints().empty());
    EXPECT_EQ(exposure.status(), "");
}

TEST_F(ExposureTest, Manual)
{
    x::net::Exposure exposure(this->_loop);
    x::net::ExposureOptions options = this->options(x::net::Exposing::Manual);

    options.publicHost = "host.example.org";
    exposure.start(options);
    EXPECT_NE(exposure.status().find("host.example.org"), std::string::npos);
    EXPECT_EQ(exposure.endpoints().front().url, "https://host.example.org:47800");
}

TEST_F(ExposureTest, Tunnel)
{
    x::net::Exposure exposure(this->_loop);

    x::testkit::fake_program(this->_sandbox, "bore", "echo 'listening at bore.pub:40123'\nexec sleep 30");
    exposure.start(this->options(x::net::Exposing::Bore));
    EXPECT_TRUE(x::testkit::wait_for([&exposure] {
        const std::vector<x::net::Endpoint> list = exposure.endpoints();

        return !list.empty() && list.front().label == "bore.pub";
    }));
    EXPECT_NE(exposure.status().find("bore.pub up"), std::string::npos);
}

TEST_F(ExposureTest, TunnelStops)
{
    x::net::Exposure exposure(this->_loop);

    x::testkit::fake_program(this->_sandbox, "bore", "exit 3");
    exposure.start(this->options(x::net::Exposing::Bore));
    EXPECT_TRUE(x::testkit::wait_for([&exposure] {return exposure.status() == "bore stopped (code 3)";}));
}

TEST_F(ExposureTest, ToolMissing)
{
    x::net::Exposure exposure(this->_loop);

    this->_sandbox.set("PATH", this->_sandbox.path("empty").string());
    exposure.start(this->options(x::net::Exposing::Ngrok));
    EXPECT_NE(exposure.status().find("ngrok is not installed"), std::string::npos);
}

TEST_F(ExposureTest, Tailnet)
{
    x::net::Exposure exposure(this->_loop);

    x::testkit::fake_program(this->_sandbox, "tailscale",
        R"(echo '{"BackendState":"Running","Self":{"DNSName":"pc.tail.ts.net.","TailscaleIPs":["100.100.1.1"]}}')");
    exposure.start(this->options(x::net::Exposing::Tailscale));
    EXPECT_TRUE(x::testkit::wait_for([&exposure] {return exposure.tailnet().up;}));
    EXPECT_EQ(exposure.tailnet().ip, "100.100.1.1");
    EXPECT_TRUE(x::testkit::wait_for([&exposure] {return exposure.status().find("enable HTTPS") != std::string::npos;}));
}
