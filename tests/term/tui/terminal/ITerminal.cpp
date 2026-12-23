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
##  @file ITerminal.cpp

File Description:
##  Unit tests of ITerminal
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "../../tools/expect_code.hpp"
#include <x/term/tui/terminal/ITerminal.hpp>
#include <gtest/gtest.h>

/* ------------------------------- make_terminal ------------------------------- */

TEST(make_terminal, NeedsATerminal)
{
    // Run by hand, the test is in a terminal: nothing to check then
    if (x::term::is_terminal()) GTEST_SKIP();
    EXPECT_CODE((void)x::term::make_terminal(), CliTTY);
}
