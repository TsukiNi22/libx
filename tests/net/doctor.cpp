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
#include "x/testkit/net/fake.hpp"
#include "x/net/doctor.hpp"
#include <gtest/gtest.h>

/* ------------------------------- doctor ------------------------------- */

TEST(doctor, Programs)
{
    x::testkit::Sandbox sandbox;
    x::app::Doctor doctor;

    sandbox.set("PATH", sandbox.path("bin").string());
    x::net::add_checks(doctor);

    const std::vector<x::app::Finding> findings = doctor.run();

    ASSERT_EQ(findings.size(), 5u);
    for (const x::app::Finding& finding: findings) {
        EXPECT_EQ(finding.result.health, x::app::Health::Warning) << finding.name;
        EXPECT_FALSE(finding.result.hint.empty());
    }
    EXPECT_TRUE(x::app::healthy(findings));
}
