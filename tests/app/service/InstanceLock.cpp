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
##  @file InstanceLock.cpp

File Description:
##  Unit tests of InstanceLock
\**************************************************************/

#include "x/app/service/InstanceLock.hpp"
#include "x/app/platform/system.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <algorithm>

/* ------------------------------- InstanceLock ------------------------------- */

TEST(InstanceLock, OnlyOne)
{
    x::testkit::Sandbox sandbox;
    x::app::InstanceLock first(sandbox.path("data/demo.lock"));
    x::app::InstanceLock second(sandbox.path("data/demo.lock"));

    EXPECT_EQ(first.owner(), std::nullopt);
    ASSERT_TRUE(first.tryLock());
    EXPECT_TRUE(first.tryLock());
    EXPECT_FALSE(second.tryLock());
    EXPECT_FALSE(second.locked());
    EXPECT_EQ(second.owner(), x::app::platform::process_id());

    first.unlock();
    EXPECT_TRUE(second.tryLock());
}

TEST(InstanceLock, ReleasedByDestructor)
{
    x::testkit::Sandbox sandbox;

    {
        x::app::InstanceLock first(sandbox.path("demo.lock"));
        ASSERT_TRUE(first.tryLock());
    }
    EXPECT_TRUE(x::app::InstanceLock(sandbox.path("demo.lock")).tryLock());
}

TEST(InstanceLock, LinesOfQLockFile)
{
    x::testkit::Sandbox sandbox;
    x::app::InstanceLock lock(sandbox.path("demo.lock"));

    x::app::write_file(sandbox.path("demo.lock"), "999999999999 stale content of a longer file\n\n\n\n\n\n");
    ASSERT_TRUE(lock.tryLock());

    const std::string content = *x::app::read_file(sandbox.path("demo.lock"));
    EXPECT_EQ(std::count(content.begin(), content.end(), '\n'), 3);
    EXPECT_TRUE(content.starts_with(std::to_string(x::app::platform::process_id()) + "\nunit_tests"));
}
