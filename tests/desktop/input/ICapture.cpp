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
##  @file ICapture.cpp

File Description:
##  Unit tests of the capture of the keys (where it is refused: a test never reads the keys of the user)
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/input/ICapture.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- ICapture ------------------------------- */

TEST(ICapture, NoSession)
{
    std::string error = "old";

    EXPECT_EQ(x::desktop::create_capture(error, {}), nullptr);
    EXPECT_FALSE(error.empty());
    EXPECT_NE(error, "old");
}

TEST(ICapture, NeverThroughXwayland)
{
    #ifndef __linux__
        GTEST_SKIP() << "Wayland is of Linux";
    #else
        std::string error;
        const x::desktop::Session session = {.display = x::desktop::DisplayServer::Wayland, .compositor = x::desktop::Compositor::Gnome, .xwayland = true};

        EXPECT_EQ(x::desktop::create_capture(error, session), nullptr);
        EXPECT_EQ(error, "Wayland gives no application the keys of the others");
    #endif
}
