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
##  @file factory.cpp

File Description:
##  Unit tests of the choice of the window backend
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/window/IWindows.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- CreateWindows ------------------------------- */

TEST(CreateWindows, CompositorWithoutAccess)
{
    std::string error;
    const x::desktop::Session session{x::desktop::DisplayServer::Wayland, x::desktop::Compositor::Unknown, true, ""};

    EXPECT_EQ(x::desktop::create_windows({.session = session, .shell = {}}, error), nullptr);
    EXPECT_EQ(error, "this Wayland compositor gives no access to its windows");
}

TEST(CreateWindows, SilentSocket)
{
    std::string error;
    const x::desktop::Session sway{x::desktop::DisplayServer::Wayland, x::desktop::Compositor::Sway, false, ""};
    const x::desktop::Session hyprland{x::desktop::DisplayServer::Wayland, x::desktop::Compositor::Hyprland, false, ""};

    EXPECT_EQ(x::desktop::create_windows({.session = sway, .shell = {}}, error), nullptr);
    EXPECT_EQ(error, "Sway does not answer on its socket (SWAYSOCK)");
    EXPECT_EQ(x::desktop::create_windows({.session = hyprland, .shell = {}}, error), nullptr);
    EXPECT_EQ(error, "Hyprland does not answer on its socket");
}
