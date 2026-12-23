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
##  @file bytes.cpp

File Description:
##  Unit tests of bytes
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/crypto/bytes.hpp"
#include <gtest/gtest.h>

/* ------------------------------- bytes ------------------------------- */

TEST(bytes, HexRoundTrip)
{
    const std::string binary("\x00\x7f\x80\xff", 4);

    EXPECT_EQ(x::security::to_hex(binary), "007f80ff");
    EXPECT_EQ(x::security::from_hex("007F80ff"), binary);
    EXPECT_EQ(x::security::from_hex(""), std::string());
}

TEST(bytes, HexRefused)
{
    EXPECT_EQ(x::security::from_hex("abc"), std::nullopt);
    EXPECT_EQ(x::security::from_hex("zz"), std::nullopt);
}

TEST(bytes, Base64RoundTrip)
{
    const std::string binary("\x00\xfb\xff\x10", 4);

    EXPECT_EQ(x::security::to_base64("Jefe"), "SmVmZQ==");
    EXPECT_EQ(x::security::from_base64("SmVmZQ=="), std::string("Jefe"));
    EXPECT_EQ(x::security::from_base64(x::security::to_base64(binary)), binary);
    EXPECT_EQ(x::security::to_base64(""), "");
}

TEST(bytes, Base64Refused)
{
    EXPECT_EQ(x::security::from_base64("abc"), std::nullopt);
    EXPECT_EQ(x::security::from_base64("ab=c"), std::nullopt);
    EXPECT_EQ(x::security::from_base64("!!!!"), std::nullopt);
}

TEST(bytes, Wipe)
{
    std::string secret = "password";

    x::security::wipe(secret);
    EXPECT_TRUE(secret.empty());
}
