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
##  @file SecretStore.cpp

File Description:
##  Unit tests of SecretStore
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/crypto/SecretStore.hpp"
#include "x/testkit/security/checks.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <cstdlib>
#include <fstream>

/* ------------------------------- SecretStore ------------------------------- */

TEST(SecretStore, FileRoundTrip)
{
    x::testkit::Sandbox sandbox;
    x::security::SecretStore store("xtest", sandbox.path("secrets"), "provider", false);

    EXPECT_EQ(store.get("api"), std::nullopt);
    store.set("api", "s3cret \"quoted\"");
    store.set("other", "value");
    EXPECT_EQ(store.get("api"), std::string("s3cret \"quoted\""));
    EXPECT_NE(store.backend(), x::security::SecretBackend::Keyring);
    EXPECT_TRUE(x::testkit::exposed_files(store.file()).empty());
    store.remove("api");
    EXPECT_EQ(store.get("api"), std::nullopt);
    EXPECT_EQ(store.get("other"), std::string("value"));
    store.remove("absent");
}

TEST(SecretStore, BrokenFileKept)
{
    x::testkit::Sandbox sandbox;
    x::security::SecretStore store("xtest", sandbox.path("secrets"), "provider", false);

    std::filesystem::create_directories(sandbox.path("secrets"));
    std::ofstream(store.file()) << "{ broken";
    try {
        (void)store.get("api");
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::Read);
    }
    EXPECT_THROW(store.set("api", "value"), utils::exception::IException);
    EXPECT_EQ(std::filesystem::file_size(store.file()), 8u); // never written over
}

TEST(SecretStore, Keyring)
{
    #ifdef _WIN32
        GTEST_SKIP() << "Secret Service only";
    #else
        x::testkit::Sandbox sandbox;
        const std::filesystem::path tool = sandbox.path("bin/secret-tool");
        const char* path = std::getenv("PATH");

        // A keyring of one entry kept beside the fake program
        std::filesystem::create_directories(tool.parent_path());
        std::ofstream(tool) << "#!/bin/sh\nstore=\"$(dirname \"$0\")/store\"\ncase \"$1\" in\n"
            "    store) cat > \"$store\" ;;\n    lookup) cat \"$store\" 2>/dev/null || exit 1 ;;\n    clear) rm -f \"$store\" ;;\nesac\n";
        std::filesystem::permissions(tool, std::filesystem::perms::owner_all);
        sandbox.set("PATH", tool.parent_path().string() + ":" + (path ? path : "/usr/bin:/bin"));
        sandbox.set("DBUS_SESSION_BUS_ADDRESS", "unix:path=/nowhere");

        x::security::SecretStore store("xtest", sandbox.path("secrets"));

        ASSERT_EQ(store.backend(), x::security::SecretBackend::Keyring);
        store.set("api", "s3cret");
        EXPECT_EQ(store.get("api"), std::string("s3cret"));
        EXPECT_FALSE(std::filesystem::exists(store.file())); // no copy in a file
        store.remove("api");
        EXPECT_EQ(store.get("api"), std::nullopt);
    #endif
}
