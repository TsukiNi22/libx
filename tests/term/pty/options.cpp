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
##  @file options.cpp

File Description:
##  Unit tests of options
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/pty/options.hpp"
#include <gtest/gtest.h>

/* ------------------------------- child_environment ------------------------------- */

TEST(child_environment, TerminalVariables)
{
    x::term::PtyOptions options;
    options.environment = {{"A", std::nullopt}, {"C", "3"}};
    const std::map<std::string, std::string> environment = x::term::platform::child_environment({"A=1", "B=x=y", "COLUMNS=5", "LINES=2", "TERM=dumb", "broken"}, options);

    EXPECT_FALSE(environment.contains("A"));
    EXPECT_FALSE(environment.contains("COLUMNS"));
    EXPECT_FALSE(environment.contains("LINES"));
    EXPECT_FALSE(environment.contains("broken"));
    EXPECT_EQ(environment.at("B"), "x=y");
    EXPECT_EQ(environment.at("C"), "3");
    EXPECT_EQ(environment.at("TERM"), "xterm-256color");
    EXPECT_EQ(environment.at("COLORTERM"), "truecolor");
    EXPECT_EQ(environment.at("LANG"), "C.UTF-8");
}

TEST(child_environment, LocaleKept)
{
    EXPECT_FALSE(x::term::platform::child_environment({"LC_ALL=fr_FR.UTF-8"}, {}).contains("LANG"));
    EXPECT_EQ(x::term::platform::child_environment({"LANG=fr_FR.UTF-8"}, {}).at("LANG"), "fr_FR.UTF-8");
}

/* ------------------------------- clamp_size ------------------------------- */

TEST(clamp_size, Limits)
{
    EXPECT_EQ(x::term::platform::clamp_size({0, 0}), (x::term::Size{2, 1}));
    EXPECT_EQ(x::term::platform::clamp_size({5000, 5000}), (x::term::Size{1000, 1000}));
    EXPECT_EQ(x::term::platform::clamp_size({80, 24}), (x::term::Size{80, 24}));
}
