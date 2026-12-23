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
##  @file Paths.cpp

File Description:
##  Unit tests of Paths
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/paths/Paths.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Paths ------------------------------- */

#ifndef _WIN32

    TEST(Paths, XdgFolders)
    {
        x::testkit::Sandbox sandbox;
        const x::app::Paths paths("demo");

        EXPECT_EQ(paths.config(), sandbox.path("home/.config/demo"));
        EXPECT_EQ(paths.data(), sandbox.path("home/.local/share/demo"));
        EXPECT_EQ(paths.state(), sandbox.path("home/.local/state/demo"));
        EXPECT_EQ(paths.cache(), sandbox.path("home/.cache/demo"));
        EXPECT_EQ(paths.runtime(), sandbox.path("runtime/demo"));
        EXPECT_EQ(paths.logs(), sandbox.path("home/.local/share/demo/logs"));
    }

    TEST(Paths, RelativeXdgIgnored)
    {
        x::testkit::Sandbox sandbox;

        sandbox.set("XDG_CONFIG_HOME", "relative");
        EXPECT_EQ(x::app::Paths("demo").config(), sandbox.path("home/.config/demo"));
    }

    TEST(Paths, RuntimeWithoutXdg)
    {
        x::testkit::Sandbox sandbox;

        sandbox.unset("XDG_RUNTIME_DIR");
        EXPECT_TRUE(x::app::Paths("demo").runtime().filename().string().starts_with("demo-"));
    }

#else

    TEST(Paths, WindowsFolders)
    {
        x::testkit::Sandbox sandbox;
        const x::app::Paths paths("demo");

        EXPECT_EQ(paths.config(), sandbox.path("local") / "demo");
        EXPECT_EQ(paths.data(), sandbox.path("local") / "demo");
        EXPECT_EQ(paths.cache(), sandbox.path("local") / "demo" / "cache");
    }

#endif

TEST(Paths, Overrides)
{
    x::testkit::Sandbox sandbox;
    const x::app::Paths paths("my-app");

    // <APP>_HOME: every folder under one root
    sandbox.set("MY_APP_HOME", sandbox.path("root").string());
    EXPECT_EQ(paths.config(), sandbox.path("root") / "config");
    EXPECT_EQ(paths.data(), sandbox.path("root") / "data");

    // <APP>_<KIND>_DIR: one folder, wins over the root
    sandbox.set("MY_APP_DATA_DIR", sandbox.path("elsewhere").string());
    EXPECT_EQ(paths.data(), sandbox.path("elsewhere"));
    EXPECT_EQ(paths.config(), sandbox.path("root") / "config");
}

TEST(Paths, InvalidName)
{
    for (const char* name: {"", "a/b", "a\\b", ".hidden", ".."}) {
        try {
            const x::app::Paths paths(name);
            FAIL() << "Expected an exception: " << name;
        } catch (const utils::exception::IException& e) {
            EXPECT_EQ(e.getCode(), utils::exception::InternalCode::InvalidArgument);
        }
    }
}

TEST(Paths, ExpandHome)
{
    x::testkit::Sandbox sandbox;

    EXPECT_EQ(x::app::expand_home("~"), x::app::home_folder());
    EXPECT_EQ(x::app::expand_home("~/notes"), x::app::home_folder() / "notes");
    EXPECT_EQ(x::app::expand_home("~user/notes"), std::filesystem::path("~user/notes"));
    EXPECT_EQ(x::app::expand_home("/tmp/~"), std::filesystem::path("/tmp/~"));
}

TEST(Paths, Executable)
{
    EXPECT_TRUE(x::app::executable_path().filename().string().starts_with("unit_tests"));
}
