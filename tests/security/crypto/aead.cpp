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
##  @file aead.cpp

File Description:
##  Unit tests of aead
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/aead.hpp"
#include <gtest/gtest.h>

/* ------------------------------- aead ------------------------------- */

TEST(aead, SealThenOpen)
{
    const std::string key = x::security::random_bytes(X_AEAD_KEY_SIZE);
    const std::string nonce = x::security::random_bytes(X_AEAD_NONCE_SIZE);
    const std::string sealed = x::security::aead_seal(key, nonce, "header", "content");

    EXPECT_EQ(sealed.size(), 7u + X_AEAD_TAG_SIZE);
    EXPECT_EQ(x::security::aead_open(key, nonce, "header", sealed), std::string("content"));
    EXPECT_EQ(x::security::aead_open(key, nonce, "", x::security::aead_seal(key, nonce, "", "")), std::string());
}

TEST(aead, Forged)
{
    const std::string key = x::security::random_bytes(X_AEAD_KEY_SIZE);
    const std::string nonce = x::security::random_bytes(X_AEAD_NONCE_SIZE);
    std::string sealed = x::security::aead_seal(key, nonce, "header", "content");

    EXPECT_EQ(x::security::aead_open(key, nonce, "other", sealed), std::nullopt);
    EXPECT_EQ(x::security::aead_open(x::security::random_bytes(X_AEAD_KEY_SIZE), nonce, "header", sealed), std::nullopt);
    EXPECT_EQ(x::security::aead_open(key, nonce, "header", "short"), std::nullopt);
    sealed[0] ^= 1;
    EXPECT_EQ(x::security::aead_open(key, nonce, "header", sealed), std::nullopt);
}

TEST(aead, BadSizes)
{
    try {
        (void)x::security::aead_seal("short", "nonce", "", "content");
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::InvalidArgument);
    }
    EXPECT_EQ(x::security::aead_open("short", "nonce", "", std::string(32, 'x')), std::nullopt);
}
