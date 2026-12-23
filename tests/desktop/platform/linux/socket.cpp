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
##  @file socket.cpp

File Description:
##  Unit tests of the Unix socket client
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeCompositor.hpp"
#include "x/desktop/platform/linux/socket.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- UnixStream ------------------------------- */

TEST(UnixStream, RequestAndAnswer)
{
    x::testkit::Sandbox sandbox;
    x::testkit::FakeCompositor compositor(x::desktop::Compositor::Hyprland, sandbox.path("s"), [](const std::uint32_t, const std::string& request) {return "<" + request + ">";});
    x::desktop::UnixStream stream(compositor.session().socket);

    ASSERT_TRUE(stream.isConnected());
    ASSERT_TRUE(stream.send("ask"));
    EXPECT_EQ(stream.readAll(), std::optional<std::string>("<ask>"));
}

TEST(UnixStream, NothingToConnectTo)
{
    x::testkit::Sandbox sandbox;

    EXPECT_FALSE(x::desktop::UnixStream(sandbox.path("none").string()).isConnected());
    EXPECT_FALSE(x::desktop::UnixStream("").isConnected());
    EXPECT_FALSE(x::desktop::UnixStream(std::string(200, 'a')).isConnected());
}
