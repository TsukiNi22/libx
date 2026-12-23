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
##  @file FakeCompositor.cpp

File Description:
##  Unit tests of the FakeCompositor
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/desktop/FakeCompositor.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- FakeCompositor ------------------------------- */

TEST(FakeCompositor, ItsSession)
{
    x::testkit::Sandbox sandbox;
    const x::testkit::FakeCompositor compositor(x::desktop::Compositor::Sway, sandbox.path("s"), {});

    EXPECT_EQ(compositor.session().display, x::desktop::DisplayServer::Wayland);
    EXPECT_EQ(compositor.session().compositor, x::desktop::Compositor::Sway);
    EXPECT_EQ(compositor.session().socket, sandbox.path("s").string());
    EXPECT_TRUE(compositor.requests().empty());
}

TEST(FakeCompositor, OnlyTheCompositorsWithASocket)
{
    x::testkit::Sandbox sandbox;

    try {
        const x::testkit::FakeCompositor compositor(x::desktop::Compositor::Kde, sandbox.path("s"), {});
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::InvalidArgument);
    }
}

TEST(FakeCompositor, SocketThatCannotBeMade)
{
    x::testkit::Sandbox sandbox;

    try {
        const x::testkit::FakeCompositor compositor(x::desktop::Compositor::Sway, sandbox.path("no/folder/s"), {});
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::SocketInit);
    }
}
