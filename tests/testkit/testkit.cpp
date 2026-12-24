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
##  @file testkit.cpp

File Description:
##  Unit tests of testkit
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/Sandbox.hpp"
#include "x/testkit/fuzz.hpp"
#include "x/version.hpp"
#include <gtest/gtest.h>
#include <stdexcept>
#include <cstdlib>

/* ------------------------------- Sandbox ------------------------------- */

TEST(Sandbox, RestoresAndRemoves)
{
    const char* before = std::getenv("HOME");
    const std::string home = before == nullptr ? "" : before;
    std::filesystem::path root;

    {
        x::testkit::Sandbox sandbox;
        root = sandbox.path();
        sandbox.set("LIBX_TEST_VARIABLE", "1");
        sandbox.set("LIBX_TEST_VARIABLE", "2");
        EXPECT_STREQ(std::getenv("LIBX_TEST_VARIABLE"), "2");
        EXPECT_TRUE(std::filesystem::is_directory(sandbox.path("home")));
    }
    EXPECT_EQ(std::getenv("LIBX_TEST_VARIABLE"), nullptr);
    EXPECT_EQ(std::getenv("HOME") == nullptr ? "" : std::string(std::getenv("HOME")), home);
    EXPECT_FALSE(std::filesystem::exists(root));
}

/* ------------------------------- fuzz ------------------------------- */

TEST(fuzz, Deterministic)
{
    std::vector<std::string> first;
    std::vector<std::string> second;

    x::testkit::fuzz({"key = 1", "[a]"}, 50, [&first](const std::string& input) {first.push_back(input);});
    x::testkit::fuzz({"key = 1", "[a]"}, 50, [&second](const std::string& input) {second.push_back(input);});
    EXPECT_EQ(first, second);
    EXPECT_EQ(first.size(), 50u);
    EXPECT_NE(x::testkit::mutate("abcdefgh", 1), x::testkit::mutate("abcdefgh", 2));
    for (std::uint64_t seed = 0; seed < 200; ++seed)
        (void)x::testkit::mutate("", seed);
}

TEST(fuzz, ReportsTheInput)
{
    EXPECT_THROW(x::testkit::fuzz({"seed"}, 1, [](const std::string&) {throw std::runtime_error("boom");}), utils::exception::IException); // xstyle: ignore LU-EXCEPTION - test: a foreign exception on purpose
    EXPECT_THROW(x::testkit::fuzz({}, 1, [](const std::string&) {}), utils::exception::IException);
}

/* ------------------------------- version ------------------------------- */

TEST(version, OfTheProject)
{
    EXPECT_EQ(x::version, "v" LIBX_VERSION);
}
