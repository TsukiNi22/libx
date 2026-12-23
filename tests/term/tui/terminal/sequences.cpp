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
##  @file sequences.cpp

File Description:
##  Unit tests of sequences
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/tui/terminal/sequences.hpp"
#include <gtest/gtest.h>

/* ------------------------------- sequences ------------------------------- */

TEST(sequences, Defaults)
{
    const std::string enter = x::term::platform::enter_sequence({});
    const std::string leave = x::term::platform::leave_sequence({});

    for (const char* mode: {"?1049", "?25", "?1000", "?1006", "?2004"}) {
        EXPECT_NE(enter.find(mode), std::string::npos) << mode;
        EXPECT_NE(leave.find(mode), std::string::npos) << mode;
    }
    EXPECT_EQ(enter.find("?1003"), std::string::npos);
}

TEST(sequences, Options)
{
    EXPECT_NE(x::term::platform::enter_sequence({true, true, true, true}).find("?1003h"), std::string::npos);
    EXPECT_EQ(x::term::platform::enter_sequence({false, false, false, false}), "\x1b[?25l");
    EXPECT_EQ(x::term::platform::leave_sequence({false, false, false, false}), "\x1b[0m\x1b[?25h");
}
