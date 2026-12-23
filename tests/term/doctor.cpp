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

#define _Attribute
#include <utils/utils.hpp>
#include <x/term/doctor.hpp>
#include <gtest/gtest.h>
#include <vector>

/* ------------------------------- doctor ------------------------------- */

TEST(doctor, PtyAndTerminal)
{
    x::app::Doctor doctor;

    x::term::add_checks(doctor);
    const std::vector<x::app::Finding> findings = doctor.run();
    ASSERT_EQ(findings.size(), 2u);
    EXPECT_EQ(findings[0].name, "pty");
    EXPECT_EQ(findings[0].result.health, x::app::Health::Ok);
    EXPECT_EQ(findings[1].name, "terminal");
    EXPECT_NE(findings[1].result.health, x::app::Health::Failure);
    EXPECT_FALSE(findings[1].result.detail.empty());
}
