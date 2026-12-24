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
##  @file web.cpp

File Description:
##  Unit tests of the context for the web servers
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/tls/Certificate.hpp"
#include "x/testkit/security/checks.hpp"
#include "x/security/tls/Context.hpp"
#include "x/security/tls/Session.hpp"
#include "x/testkit/Sandbox.hpp"
#include "x/app/paths/files.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Context::web ------------------------------- */

// A client of the web asking the test server for this name
_nodiscard static bool reaches(const x::security::Context& web, const std::string& name)
{
    const x::security::Context context = x::security::Context::server(x::testkit::test_identity());
    x::security::Session server(context);
    x::security::Session client(web, name);

    return x::testkit::handshake(client, server);
}

// The code of what the authority file makes web() throw, Undefined: nothing thrown
_nodiscard static utils::exception::InternalCode refused(const std::filesystem::path& authority)
{
    try {
        (void)x::security::Context::web(authority);
    } catch (const utils::exception::IException& error) {
        return error.getCode();
    }
    return utils::exception::InternalCode::Undefined;
}

TEST(web, CertificateAndNameChecked)
{
    x::testkit::Sandbox sandbox;

    x::app::write_file(sandbox.path("authority.pem"), x::testkit::test_identity().certificate);

    const x::security::Context web = x::security::Context::web(sandbox.path("authority.pem"));

    EXPECT_TRUE(reaches(web, "localhost"));
    EXPECT_TRUE(reaches(web, "127.0.0.1"));
    EXPECT_TRUE(reaches(web, "::1"));
    EXPECT_FALSE(reaches(web, "example.invalid"));
    EXPECT_FALSE(reaches(web, "127.0.0.2"));
    EXPECT_THROW(x::security::Session(web, ""), utils::exception::ErrorException);
}

TEST(web, UnknownAuthority)
{
    x::testkit::Sandbox sandbox;
    x::security::CertificateOptions options;

    options.app = "libx-other";
    x::app::write_file(sandbox.path("other.pem"), x::security::generate_identity(options).certificate);
    EXPECT_FALSE(reaches(x::security::Context::web(sandbox.path("other.pem")), "localhost"));
    EXPECT_FALSE(reaches(x::security::Context::web(), "localhost")); // of the system
}

TEST(web, BadAuthorityFile)
{
    x::testkit::Sandbox sandbox;

    x::app::write_file(sandbox.path("text.pem"), "not a certificate\n");
    EXPECT_EQ(refused(sandbox.path("absent.pem")), utils::exception::InternalCode::Read);
    EXPECT_EQ(refused(sandbox.path("text.pem")), utils::exception::InternalCode::Encryption);
}
