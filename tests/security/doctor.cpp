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
##  @file doctor.cpp

File Description:
##  Unit tests of doctor
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/doctor.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>

/* ------------------------------- doctor ------------------------------- */

TEST(doctor, Checks)
{
    x::testkit::Sandbox sandbox;
    x::app::Doctor doctor;

    sandbox.unset("DBUS_SESSION_BUS_ADDRESS");
    x::security::add_checks(doctor);

    const std::vector<x::app::Finding> findings = doctor.run();

    ASSERT_EQ(findings.size(), 3u);
    EXPECT_EQ(findings[0].name, "tls");
    EXPECT_NE(findings[0].result.detail.find("TLS 1.3"), std::string::npos);
    EXPECT_EQ(findings[1].name, "argon2id");
    EXPECT_EQ(findings[2].name, "secrets");
    EXPECT_FALSE(findings[2].result.detail.empty());
}
