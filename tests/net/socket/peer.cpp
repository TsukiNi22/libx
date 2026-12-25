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
##  @file peer.cpp

File Description:
##  Unit tests of the peer of a local socket
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/testkit/net/fake.hpp"
#include "x/net/socket/Local.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#if !defined(UTILS_WINDOWS)
    #include <unistd.h>
#endif

/* ------------------------------- LocalStream::peer ------------------------------- */

TEST(LocalPeer, TellsWhoIsThere)
{
    x::testkit::Sandbox sandbox;
    x::net::LocalListener listener(sandbox.path("socket"));
    std::optional<x::net::LocalStream> client = x::net::connect_local(sandbox.path("socket"));
    std::optional<x::net::LocalStream> server;

    ASSERT_TRUE(client.has_value());
    ASSERT_TRUE(x::testkit::wait_for([&] {return (server = listener.accept()).has_value();}));

    const std::optional<x::net::LocalPeer> peer = server->peer();

    #if defined(UTILS_WINDOWS)
        if (!peer) GTEST_SKIP() << "no process id of a local peer, as under wine";
    #endif
    ASSERT_TRUE(peer.has_value());
    #if defined(UTILS_WINDOWS)
        EXPECT_GT(peer->pid, 0);
        EXPECT_EQ(peer->uid, -1);
    #else
        EXPECT_EQ(peer->pid, ::getpid());
        EXPECT_EQ(peer->uid, static_cast<long long>(::getuid()));
    #endif
}
