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
##  @file Doctor.cpp

File Description:
##  Unit tests of Doctor
\**************************************************************/

#include "x/app/doctor/Doctor.hpp"
#include <gtest/gtest.h>
#include <stdexcept>

/* ------------------------------- Doctor ------------------------------- */

TEST(Doctor, Report)
{
    x::app::Doctor doctor;

    doctor.add("openssl", []() {return x::app::CheckResult{x::app::Health::Ok, "3.5", ""};})
        .add("tray", []() {return x::app::CheckResult{x::app::Health::Warning, "no tray", "install it"};});
    EXPECT_TRUE(x::app::healthy(doctor.run()));
    EXPECT_EQ(x::app::report_text(doctor.run()),
        "ok       openssl  3.5\nwarning  tray     no tray\n                  -> install it\n");

    doctor.add("display", []() -> x::app::CheckResult {throw std::runtime_error("no display");}); // xstyle: ignore LU-EXCEPTION
    const std::vector<x::app::Finding> findings = doctor.run();
    EXPECT_FALSE(x::app::healthy(findings));
    EXPECT_EQ(findings.back().result.detail, "no display");
    EXPECT_EQ(x::app::report_json(findings)["healthy"], false);
    EXPECT_EQ(x::app::report_json(findings)["checks"][2]["health"], "failure");
}

TEST(Doctor, FindProgram)
{
    #ifndef _WIN32
        EXPECT_TRUE(x::app::find_program("sh").has_value());
    #else
        EXPECT_TRUE(x::app::find_program("cmd").has_value());
    #endif
    EXPECT_EQ(x::app::find_program("no-such-program-of-libx"), std::nullopt);
}
