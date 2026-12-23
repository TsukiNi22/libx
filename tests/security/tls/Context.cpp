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
##  @file Context.cpp

File Description:
##  Unit tests of Context
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/security/checks.hpp"
#include "x/security/tls/Context.hpp"
#include <gtest/gtest.h>

/* ------------------------------- Context ------------------------------- */

TEST(Context, Roles)
{
    const x::security::Context server = x::security::Context::server(x::testkit::test_identity());
    const x::security::Context client = x::security::Context::client();

    EXPECT_EQ(server.role(), x::security::TlsRole::Server);
    EXPECT_EQ(client.role(), x::security::TlsRole::Client);
    EXPECT_NE(server.handle(), nullptr);
    EXPECT_NE(x::security::tls_summary().find("TLS 1.3"), std::string::npos);
}

TEST(Context, BadIdentity)
{
    try {
        const x::security::Context server = x::security::Context::server({"not a certificate", "not a key"});
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::Encryption);
    }
}

TEST(Context, OldTlsRefused)
{
    const x::security::Context server = x::security::Context::server(x::testkit::test_identity());

    EXPECT_FALSE(x::testkit::accepts_old_tls(server));
}
