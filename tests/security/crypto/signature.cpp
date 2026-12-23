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
##  @file signature.cpp

File Description:
##  Unit tests of the signature check
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/security/crypto/signature.hpp"
#include <gtest/gtest.h>

// Test 2 of RFC 8032: message 0x72
static const std::string KEY = "-----BEGIN PUBLIC KEY-----\n"
    "MCowBQYDK2VwAyEAPUAXw+hDiVqStwqnTRt+vJyYLM8uxJaMwM1V8Sr0Zgw=\n"
    "-----END PUBLIC KEY-----\n";

static std::string from_hex(std::string_view text)
{
    std::string bytes;

    for (std::size_t i = 0; i + 1 < text.size(); i += 2)
        bytes += static_cast<char>(std::stoi(std::string(text.substr(i, 2)), nullptr, 16));
    return bytes;
}

static const std::string SIGNATURE = from_hex(
    "92a009a9f0d4cab8720e820b5f642540a2b27b5416503f8fb3762223ebdb69da"
    "085ac1e43e15996e458f3613d0f11d8c387b2eaeb4302aeeb00d291612bb0c00");

/* ------------------------------- Signature ------------------------------- */

TEST(Signature, KnownVector)
{
    EXPECT_TRUE(x::security::verify_signature("\x72", SIGNATURE, KEY));
}

TEST(Signature, Refused)
{
    std::string altered = SIGNATURE;
    altered[0] = static_cast<char>(altered[0] ^ 1);

    EXPECT_FALSE(x::security::verify_signature("\x73", SIGNATURE, KEY));
    EXPECT_FALSE(x::security::verify_signature("\x72", altered, KEY));
    EXPECT_FALSE(x::security::verify_signature("\x72", SIGNATURE.substr(0, 63), KEY));
    EXPECT_FALSE(x::security::verify_signature("\x72", "", KEY));
}

TEST(Signature, UnusableKey)
{
    try {
        (void)x::security::verify_signature("\x72", SIGNATURE, "not a key");
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::InvalidArgument);
    }
}
