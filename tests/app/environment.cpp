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
##  @file environment.cpp

File Description:
##  Unit tests of environment
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/environment.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <map>

/* ------------------------------- Environment ------------------------------- */

_nodiscard static x::app::Environment fake(std::map<std::string, std::string, std::less<>> values)
{
    return [values](std::string_view name) -> std::optional<std::string> {
        const auto found = values.find(name);

        if (found == values.end()) return std::nullopt;
        return found->second;
    };
}

TEST(Environment, DisplayOfEitherServer)
{
    EXPECT_TRUE(x::app::has_display(fake({{"DISPLAY", ":0"}})));
    EXPECT_TRUE(x::app::has_display(fake({{"WAYLAND_DISPLAY", "wayland-0"}})));
    #ifdef _WIN32
        EXPECT_TRUE(x::app::has_display(fake({})));
    #else
        EXPECT_FALSE(x::app::has_display(fake({})));
        EXPECT_FALSE(x::app::has_display(fake({{"XDG_SESSION_TYPE", "tty"}})));
    #endif
}

TEST(Environment, DisplayOfTheProcess)
{
    x::testkit::Sandbox sandbox;

    sandbox.unset("WAYLAND_DISPLAY");
    sandbox.set("DISPLAY", ":99");
    EXPECT_TRUE(x::app::has_display());

    sandbox.unset("DISPLAY");
    #ifdef _WIN32
        EXPECT_TRUE(x::app::has_display());
    #else
        EXPECT_FALSE(x::app::has_display());
    #endif
}
