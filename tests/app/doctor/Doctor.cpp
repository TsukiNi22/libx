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
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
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

    doctor.add("display", []() -> x::app::CheckResult {throw std::runtime_error("no display");}); // xstyle: ignore LU-EXCEPTION - test: a foreign exception on purpose
    const std::vector<x::app::Finding> findings = doctor.run();
    EXPECT_FALSE(x::app::healthy(findings));
    EXPECT_EQ(findings.back().result.detail, "no display");
    EXPECT_EQ(x::app::report_json(findings)["healthy"], false);
    EXPECT_EQ(x::app::report_json(findings)["checks"][2]["health"], "failure");
}

// A PATH of the test: the one of the machine says nothing sure (wine of a container)
TEST(Doctor, FindProgram)
{
    x::testkit::Sandbox sandbox;
    #ifndef _WIN32
        const std::string file = "tool";
    #else
        const std::string file = "tool.exe";
    #endif

    x::app::write_file(sandbox.path("bin/" + file), "");
    std::filesystem::permissions(sandbox.path("bin/" + file), std::filesystem::perms::owner_exec, std::filesystem::perm_options::add);
    sandbox.set("PATH", sandbox.path("bin").string());
    EXPECT_EQ(x::app::find_program("tool"), sandbox.path("bin") / file);
    EXPECT_EQ(x::app::find_program("no-such-program-of-libx"), std::nullopt);
}

#ifdef _WIN32

    TEST(Doctor, FindScript)
    {
        x::testkit::Sandbox sandbox;

        x::app::write_file(sandbox.path("bin/batch.cmd"), "");
        sandbox.set("PATH", sandbox.path("bin").string());
        sandbox.set("PATHEXT", ".EXE;.CMD");
        EXPECT_EQ(x::app::find_program("batch"), sandbox.path("bin") / "batch.cmd");
        sandbox.set("PATHEXT", ".EXE");
        EXPECT_EQ(x::app::find_program("batch"), std::nullopt);
    }

#endif
