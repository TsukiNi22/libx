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
##  Unit tests of the desktop probes
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/doctor.hpp"
#include <gtest/gtest.h>
#include <vector>

/* ------------------------------- DesktopDoctor ------------------------------- */

TEST(DesktopDoctor, NoSessionIsOnlyAWarning)
{
    x::app::Doctor doctor;

    x::desktop::add_checks(doctor, {.session = {}, .shell = {}}, {.screen = {100, 100}, .session = {}});
    const std::vector<x::app::Finding> findings = doctor.run();

    ASSERT_EQ(findings.size(), 3u);
    EXPECT_EQ(findings[0].name, "windows");
    EXPECT_EQ(findings[1].name, "input");
    EXPECT_EQ(findings[2].name, "clipboard");
    for (const x::app::Finding& finding: findings) {
        EXPECT_EQ(finding.result.health, x::app::Health::Warning);
        EXPECT_EQ(finding.result.detail, "no graphical session");
    }
}
