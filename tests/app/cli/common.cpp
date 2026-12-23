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
##  @file common.cpp

File Description:
##  Unit tests of common
\**************************************************************/

#define _Arguments
#define _Exception
#include <utils/utils.hpp>
#include "x/app/cli/common.hpp"
#include <gtest/gtest.h>

static const x::app::CommonFlag ALL = x::app::CommonFlag::Tty | x::app::CommonFlag::Gui | x::app::CommonFlag::Web
    | x::app::CommonFlag::Json | x::app::CommonFlag::Doctor | x::app::CommonFlag::Completion | x::app::CommonFlag::Version;

// As an application does: a usage, and the name of the binary first (ignored by the parser)
static x::app::Common parse(utils::arguments::ArgParser& parser, const std::vector<std::string>& argv)
{
    std::vector<std::string> line = {"demo"};

    line.insert(line.end(), argv.begin(), argv.end());
    parser.setDefaultUsage();
    return x::app::read_common(parser.parse(line));
}

/* ------------------------------- common ------------------------------- */

TEST(common, Flags)
{
    utils::arguments::ArgParser parser("demo");

    x::app::add_common_flags(parser, ALL);
    EXPECT_EQ(parse(parser, {"-t"}).interface, x::app::Interface::Tty);
    EXPECT_EQ(parse(parser, {"--gui"}).interface, x::app::Interface::Gui);
    EXPECT_EQ(parse(parser, {"--tty", "--web"}).interface, x::app::Interface::Web);
    EXPECT_TRUE(parse(parser, {"--json", "--doctor"}).json);
    EXPECT_TRUE(parse(parser, {"-V"}).version);
    EXPECT_EQ(parse(parser, {"--completion", "zsh"}).completion, "zsh");
    EXPECT_EQ(parse(parser, {}).interface, x::app::Interface::Auto);
    EXPECT_THROW((void)parse(parser, {"--completion", "cmd"}), utils::exception::IException);
}

TEST(common, FlagsOfTheApplicationKept)
{
    utils::arguments::ArgParser parser("demo");

    parser.setFlag("tty", {"T", "", "terminal", ""}, {}, "of the application");
    parser.setFlag("trace", {"t", "", "trace", ""}, {}, "uses -t");
    x::app::add_common_flags(parser, x::app::CommonFlag::Tty | x::app::CommonFlag::Gui);

    EXPECT_EQ(std::get<2>(parser.getFlags().at("tty").flag), "terminal");
    EXPECT_EQ(std::get<0>(parser.getFlags().at("gui").flag), "g");
    EXPECT_EQ(parse(parser, {"-T"}).interface, x::app::Interface::Tty);
}

TEST(common, ShortLetterTaken)
{
    utils::arguments::ArgParser parser("demo");

    parser.setFlag("trace", {"t", "", "trace", ""}, {}, "uses -t");
    x::app::add_common_flags(parser, x::app::CommonFlag::Tty);
    EXPECT_EQ(std::get<0>(parser.getFlags().at("tty").flag), "");
    EXPECT_EQ(parse(parser, {"--tty"}).interface, x::app::Interface::Tty);
}
