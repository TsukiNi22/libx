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
##  @file TextLog.cpp

File Description:
##  Unit tests of TextLog
\**************************************************************/

#include "x/app/log/TextLog.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <regex>

/* ------------------------------- TextLog ------------------------------- */

TEST(TextLog, TimestampedLines)
{
    x::testkit::Sandbox sandbox;
    x::app::TextLog log(sandbox.path("data/debug.log"));

    log.write("[core 1] start: ok");
    EXPECT_TRUE(std::regex_match(*x::app::read_file(log.file()),
        std::regex("\\d{4}-\\d{2}-\\d{2} \\d{2}:\\d{2}:\\d{2}\\.\\d{3} \\[core 1\\] start: ok\n")));
}

TEST(TextLog, Rotation)
{
    x::testkit::Sandbox sandbox;
    x::app::TextLog log(sandbox.path("debug.log"), 100);

    log.write(std::string(60, 'a'));
    log.write(std::string(60, 'b'));
    log.write(std::string(60, 'c'));
    EXPECT_NE(x::app::read_file(log.file())->find('c'), std::string::npos);
    EXPECT_EQ(x::app::read_file(log.file())->find('b'), std::string::npos);
    EXPECT_NE(x::app::read_file(sandbox.path("debug.log.1"))->find('b'), std::string::npos);
}
