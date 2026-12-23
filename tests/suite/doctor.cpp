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
##  Unit tests of the doctor checks of the suite
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/suite/doctor.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Doctor ------------------------------- */

TEST(SuiteDoctor, MissingDownloadProgram)
{
    x::app::Doctor doctor;
    x::suite::add_checks(doctor, "x-no-such-curl");

    const std::vector<x::app::Finding> findings = doctor.run();
    ASSERT_EQ(findings.size(), 1U);
    EXPECT_EQ(findings[0].name, "update");
    EXPECT_EQ(findings[0].result.health, x::app::Health::Warning);
    EXPECT_FALSE(findings[0].result.hint.empty());
}
