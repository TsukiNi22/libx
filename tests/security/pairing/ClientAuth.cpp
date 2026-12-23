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
##  @file ClientAuth.cpp

File Description:
##  Unit tests of ClientAuth
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/ClientAuth.hpp"
#include "x/testkit/security/checks.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include <gtest/gtest.h>

/* ------------------------------- ClientAuth ------------------------------- */

_nodiscard static x::app::Value challenge(const bool known)
{
    return {
        {"t", "challenge"},
        {"nonce", x::security::to_base64(std::string(32, 'n'))},
        {"salt", x::security::to_base64(std::string(16, 's'))},
        {"known", known},
    };
}

TEST(ClientAuth, Nothing)
{
    x::security::ClientAuth client("xtest", "print", x::testkit::fast_cost());

    EXPECT_EQ(client.nonce().size(), 32u);
    EXPECT_FALSE(client.answer(challenge(false), "", "00ff", false).has_value());
    EXPECT_FALSE(client.answer(challenge(true), "", "", false).has_value());
    EXPECT_FALSE(client.answer(challenge(true), "", "not hexadecimal", false).has_value());
    EXPECT_FALSE(client.verify({{"proof", ""}}));
    EXPECT_FALSE(client.verify(x::app::Value()));
}

TEST(ClientAuth, MalformedChallenge)
{
    x::security::ClientAuth client("xtest", "print", x::testkit::fast_cost());
    x::app::Value salted = challenge(false);

    EXPECT_FALSE(client.answer(x::app::Value::array(), "ABC", "", false).has_value());
    EXPECT_FALSE(client.answer({{"nonce", "????"}}, "ABC", "", false).has_value());
    salted["salt"] = x::security::to_base64("short");
    EXPECT_FALSE(client.answer(salted, "ABC", "", false).has_value());
}

TEST(ClientAuth, DeviceSecret)
{
    x::security::ClientAuth client("xtest", "print", x::testkit::fast_cost());
    const std::optional<x::app::Value> message = client.answer(challenge(true), "", x::security::to_hex(std::string(32, 'k')), true);

    ASSERT_TRUE(message);
    EXPECT_EQ((*message)["method"], "device");
    EXPECT_EQ((*message)["remember"], true);
    EXPECT_EQ((*message)["proof"].get<std::string>().size(), 64u);
    EXPECT_FALSE(client.verify({{"proof", (*message)["proof"]}})); // the proof of the client is not the one of the host
}
