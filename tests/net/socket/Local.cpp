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
##  @file Local.cpp

File Description:
##  Unit tests of the local sockets
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/net/socket/Local.hpp"
#include "x/testkit/net/fake.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <optional>
#include <chrono>
#include <memory>
#include <string>

#ifndef _WIN32
    #include <sys/socket.h>
    #include <sys/stat.h>
    #include <sys/un.h>
    #include <unistd.h>
    #include <cstring>
#endif

using namespace std::chrono_literals;

/* ------------------------------- Local ------------------------------- */

static std::optional<x::net::LocalStream> accepted(x::net::LocalListener& listener)
{
    std::optional<x::net::LocalStream> peer;

    (void)x::testkit::wait_for([&] {peer = listener.accept(); return peer.has_value();});
    return peer;
}

TEST(Local, BothWays)
{
    x::testkit::Sandbox sandbox;
    x::net::LocalListener listener(sandbox.path("s"));

    EXPECT_FALSE(listener.accept().has_value()); // nobody waiting

    std::optional<x::net::LocalStream> client = x::net::connect_local(sandbox.path("s"));
    ASSERT_TRUE(client.has_value());
    std::optional<x::net::LocalStream> server = accepted(listener);
    ASSERT_TRUE(server.has_value());

    std::string received;
    EXPECT_TRUE(client->send("ping"));
    EXPECT_TRUE(client->drain(1s));
    EXPECT_TRUE(x::testkit::wait_for([&] {(void)server->receive(received, 10ms); return received == "ping";}));
    received.clear();
    EXPECT_TRUE(server->send("pong"));
    EXPECT_TRUE(x::testkit::wait_for([&] {(void)client->receive(received, 10ms); return received == "pong";}));
    received.clear();
    EXPECT_TRUE(client->receive(received, 0ms)); // nothing, still open
    EXPECT_TRUE(received.empty());
    server.reset();
    EXPECT_TRUE(x::testkit::wait_for([&] {return !client->receive(received, 10ms);}));
}

TEST(Local, PeerThatDoesNotRead)
{
    x::testkit::Sandbox sandbox;
    x::net::LocalListener listener(sandbox.path("s"));
    std::optional<x::net::LocalStream> client = x::net::connect_local(sandbox.path("s"));
    ASSERT_TRUE(client.has_value());

    // Queued, never blocking. Windows takes a first large write whole: queued once its buffer is full
    for (int i = 0; i < 4 && client->pending() == 0; ++i) EXPECT_TRUE(client->send(std::string(16 * 1024 * 1024, 'x')));
    EXPECT_GT(client->pending(), 0U);
    EXPECT_FALSE(client->drain(50ms));
}

TEST(Local, OneListenerAndItsFile)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path("s");
    {
        x::net::LocalListener listener(file);

        EXPECT_THROW(x::net::LocalListener second(file), utils::exception::IException);
        EXPECT_TRUE(x::net::connect_local(file).has_value()); // the first one still listens
    }
    EXPECT_FALSE(std::filesystem::exists(file));
    EXPECT_FALSE(x::net::connect_local(file).has_value());
}

TEST(Local, NeverAFileOfTheUser)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path("notes");

    x::app::write_file(file, "kept");
    EXPECT_THROW(x::net::LocalListener listener(file), utils::exception::IException);
    EXPECT_EQ(x::app::read_file(file), "kept");
    EXPECT_FALSE(x::net::connect_local(file).has_value());
}

TEST(Local, PathTooLong)
{
    x::testkit::Sandbox sandbox;
    const std::filesystem::path file = sandbox.path(std::string(200, 's'));

    EXPECT_THROW(x::net::LocalListener listener(file), utils::exception::IException);
    EXPECT_THROW((void)x::net::connect_local(file), utils::exception::IException);
    EXPECT_THROW((void)x::net::connect_local(""), utils::exception::IException);
}

#ifndef _WIN32

    TEST(Local, OnlyForTheAccount)
    {
        x::testkit::Sandbox sandbox;
        x::net::LocalListener listener(sandbox.path("s"));
        struct stat info = {};

        ASSERT_EQ(::stat(sandbox.path("s").c_str(), &info), 0);
        EXPECT_EQ(info.st_mode & (S_IRWXG | S_IRWXO), 0U);
    }

    TEST(Local, SocketOfAKilledProgram)
    {
        x::testkit::Sandbox sandbox;
        const std::string file = sandbox.path("s").string();
        sockaddr_un address = {};
        const int stale = ::socket(AF_UNIX, SOCK_STREAM, 0); // xstyle: ignore LU-SOCKET (a socket left by a killed program)

        ASSERT_GE(stale, 0);
        address.sun_family = AF_UNIX;
        ASSERT_LT(file.size(), sizeof(address.sun_path));
        std::memcpy(address.sun_path, file.c_str(), file.size() + 1);
        ASSERT_EQ(::bind(stale, reinterpret_cast<const sockaddr*>(&address), sizeof(address)), 0);
        (void)::close(stale); // the file stays, nobody listens

        x::net::LocalListener listener(file);
        EXPECT_TRUE(x::net::connect_local(file).has_value());
    }

    TEST(Local, FileOfALaterListenerKept)
    {
        x::testkit::Sandbox sandbox;
        const std::filesystem::path file = sandbox.path("s");
        std::unique_ptr<x::net::LocalListener> first = std::make_unique<x::net::LocalListener>(file);

        std::filesystem::remove(file);
        const x::net::LocalListener second(file);
        first.reset();
        EXPECT_TRUE(std::filesystem::exists(file));
    }

#endif
