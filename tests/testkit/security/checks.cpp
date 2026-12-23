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
##  @file checks.cpp

File Description:
##  Unit tests of checks
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/security/checks.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <fstream>

/* ------------------------------- checks ------------------------------- */

TEST(checks, LeakedSecrets)
{
    const std::vector<std::string> secrets = {"hunter22", "not there", "", "\x01\xab\xff"};
    const std::string log = "password=hunter22 key=01abff";

    EXPECT_EQ(x::testkit::leaked_secrets(log, secrets), (std::vector<std::size_t>{0, 3}));
    EXPECT_EQ(x::testkit::leaked_secrets("01ABFF " + x::security::to_base64("hunter22"), secrets), (std::vector<std::size_t>{0, 3}));
    EXPECT_TRUE(x::testkit::leaked_secrets("clean", secrets).empty());
}

TEST(checks, ExposedFiles)
{
    #ifdef _WIN32
        GTEST_SKIP() << "POSIX permissions";
    #endif
    constexpr std::filesystem::perms owner = std::filesystem::perms::owner_all;
    const x::testkit::Sandbox sandbox;
    const std::filesystem::path folder = sandbox.path("private");
    const std::filesystem::path file = folder / "key";

    std::filesystem::create_directories(folder);
    std::ofstream(file) << "key";
    std::filesystem::permissions(folder, owner);
    std::filesystem::permissions(file, owner);
    EXPECT_TRUE(x::testkit::exposed_files(folder).empty());
    std::filesystem::permissions(file, owner | std::filesystem::perms::others_read);
    EXPECT_EQ(x::testkit::exposed_files(folder), std::vector<std::filesystem::path>{file});
}

TEST(checks, Handshake)
{
    const x::security::Context server = x::security::Context::server(x::testkit::test_identity());
    const x::security::Context client = x::security::Context::client();
    x::security::Session first(client);
    x::security::Session second(server);

    EXPECT_TRUE(x::testkit::handshake(first, second));
}

TEST(checks, HandshakeFails)
{
    const x::security::Context client = x::security::Context::client();
    x::security::Session first(client);
    x::security::Session second(client); // two clients

    EXPECT_FALSE(x::testkit::handshake(first, second));
}

TEST(checks, OldTlsRefused)
{
    EXPECT_FALSE(x::testkit::accepts_old_tls(x::security::Context::server(x::testkit::test_identity())));
}

TEST(checks, Identity)
{
    EXPECT_EQ(&x::testkit::test_identity(), &x::testkit::test_identity());
    EXPECT_NE(x::testkit::test_identity().certificate.find("BEGIN CERTIFICATE"), std::string::npos);
}
