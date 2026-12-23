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
##  @file Loop.cpp

File Description:
##  Unit tests of Loop
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/net/socket/Socket.hpp"
#include "x/testkit/net/fake.hpp"
#include "x/net/loop/Loop.hpp"
#include <gtest/gtest.h>
#include <functional>
#include <atomic>

/* ------------------------------- Loop ------------------------------- */

TEST(Loop, PostAndInvoke)
{
    x::net::Loop loop;
    std::atomic<bool> inside = false;
    bool direct = false;

    loop.invoke([&direct] {direct = true;}); // not started: run at once
    EXPECT_TRUE(direct);
    loop.start();
    EXPECT_FALSE(loop.inside());
    loop.post([&] {inside = loop.inside();});
    EXPECT_TRUE(x::testkit::wait_for([&inside] {return inside.load();}));

    bool nested = false;

    loop.invoke([&] {loop.invoke([&nested] {nested = true;});});
    EXPECT_TRUE(nested);
}

TEST(Loop, Timers)
{
    x::net::Loop loop;
    std::atomic<int> once = 0;
    std::atomic<int> repeated = 0;
    std::atomic<int> cancelled = 0;
    std::size_t every = 0;

    (void)loop.after(std::chrono::milliseconds(10), [&once] {++once;});
    every = loop.every(std::chrono::milliseconds(5), [&repeated] {++repeated;});
    loop.cancel(loop.after(std::chrono::milliseconds(10), [&cancelled] {++cancelled;}));
    loop.cancel(12345);
    loop.start();
    EXPECT_TRUE(x::testkit::wait_for([&] {return once == 1 && repeated >= 3;}));
    loop.invoke([&loop, every] {loop.cancel(every);});

    const int stopped = repeated;

    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    EXPECT_EQ(repeated, stopped);
    EXPECT_EQ(once, 1);
    EXPECT_EQ(cancelled, 0);
}

TEST(Loop, Watch)
{
    x::net::Loop loop;
    x::net::Socket receiver = x::net::Socket::udp("127.0.0.1", 0);
    x::net::Socket sender = x::net::Socket::udp("127.0.0.1", 0);
    const x::net::IpAddress loopback = x::net::IpAddress::parse("127.0.0.1").value_or(x::net::IpAddress{});
    std::atomic<int> turns = 0;

    loop.watch(receiver.fd(), [&](const x::net::Ready& ready) {
        std::string data;
        x::net::Peer from;

        if (ready.readable && receiver.receiveFrom(data, from) == x::net::Io::Done) ++turns;
        loop.unwatch(receiver.fd()); // from its own callback
    });
    loop.start();
    EXPECT_TRUE(sender.sendTo(loopback, receiver.port(), "one"));
    EXPECT_TRUE(x::testkit::wait_for([&turns] {return turns == 1;}));
    EXPECT_TRUE(sender.sendTo(loopback, receiver.port(), "two"));
    std::this_thread::sleep_for(std::chrono::milliseconds(30));
    EXPECT_EQ(turns, 1);
    loop.stop();
}

TEST(Loop, ThrowingCallbacks)
{
    x::net::Loop loop;
    std::atomic<bool> after = false;
    const std::function<void(void)> thrower = [] {throw utils::exception::ErrorException(utils::exception::InternalCode::Undefined, "boom");};

    EXPECT_THROW(loop.invoke(thrower), utils::exception::IException);
    loop.start();
    EXPECT_THROW(loop.invoke(thrower), utils::exception::IException); // given back to the caller
    loop.post(thrower);
    loop.post([&after] {after = true;});
    EXPECT_TRUE(x::testkit::wait_for([&after] {return after.load();}));
}

TEST(Loop, Stopped)
{
    x::net::Loop loop;
    bool run = false;

    loop.start();
    loop.stop();
    loop.stop();
    loop.invoke([&run] {run = true;});
    EXPECT_TRUE(run);
}
