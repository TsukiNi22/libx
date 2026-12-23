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
##  @file text.cpp

File Description:
##  Unit tests of the checks made on the names of a manifest and of a feed
\**************************************************************/

#include "x/suite/text.hpp"
#include <gtest/gtest.h>
#include <string>

TEST(Text, ALine)
{
    EXPECT_TRUE(x::suite::is_line("xsuite 1.0 - été"));
    EXPECT_TRUE(x::suite::is_line(std::string(300, 'a')));
    EXPECT_FALSE(x::suite::is_line(""));
    EXPECT_FALSE(x::suite::is_line(std::string(301, 'a')));
    EXPECT_FALSE(x::suite::is_line("two\nlines"));
    EXPECT_FALSE(x::suite::is_line("back\rward"));
    EXPECT_FALSE(x::suite::is_line("\x1b[2J")); // xstyle: ignore LU-ANSI (hostile name)
    EXPECT_FALSE(x::suite::is_line("del\x7f"));
    EXPECT_FALSE(x::suite::is_line(std::string("nul\0byte", 8)));
}

TEST(Text, ANameInsideAFolder)
{
    EXPECT_TRUE(x::suite::is_file_name("xsuite-1.0.0-1.x86_64.rpm"));
    for (const char* hostile: {"", ".", "..", "../x", "a/b", "a\\b", "/etc/passwd", "C:", "C:x", ".hidden", "-rf", "--help", "a\nb"}) {
        EXPECT_FALSE(x::suite::is_file_name(hostile)) << hostile;
    }
}
