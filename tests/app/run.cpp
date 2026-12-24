/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file run.cpp

File Description:
##  Unit tests of run_main
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/app/run.hpp"
#include <gtest/gtest.h>
#include <stdexcept>
#include <string>

/* ------------------------------- RunMain ------------------------------- */

// What `body` gives, and what is written on the standard error meanwhile
_nodiscard static std::pair<int, std::string> run(const std::function<int(void)>& body)
{
    testing::internal::CaptureStderr();

    const int code = x::app::run_main("xtool", body);

    return {code, testing::internal::GetCapturedStderr()};
}

TEST(RunMain, CodeOfTheBody)
{
    EXPECT_EQ(run([] {return 0;}), std::make_pair(0, std::string()));
    EXPECT_EQ(run([] {return 3;}), std::make_pair(3, std::string()));
}

TEST(RunMain, ExitIsASuccess)
{
    const auto [code, error] = run([]() -> int {throw utils::exception::NoneException(utils::exception::InternalCode::Exit);});

    EXPECT_EQ(code, OK);
    EXPECT_TRUE(error.empty()) << error;
}

TEST(RunMain, ErrorOfLibutils)
{
    const auto [code, error] = run([]() -> int {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no such host");
    });

    EXPECT_EQ(code, KO);
    EXPECT_EQ(error.rfind("xtool: ", 0), 0u) << error;
    EXPECT_NE(error.find("no such host"), std::string::npos) << error;
}

TEST(RunMain, OtherErrors)
{
    EXPECT_EQ(run([]() -> int {throw std::runtime_error("broken");}), std::make_pair(KO, std::string("xtool: broken\n"))); // xstyle: ignore LU-EXCEPTION (an error from outside libutils is what is tested)
    EXPECT_EQ(run([]() -> int {throw 42;}), std::make_pair(KO, std::string("xtool: unknown error\n")));
    EXPECT_EQ(run({}).first, KO);
}
