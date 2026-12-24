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
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/aead.hpp"
#include <gtest/gtest.h>
#include <string>
#include <span>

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

_nodiscard static std::span<const std::byte> view(std::string_view data)
{
    return std::as_bytes(std::span(data));
}

TEST(aead, SpansSameAsStrings)
{
    const std::string key = x::security::random_bytes(X_AEAD_KEY_SIZE);
    const std::string nonce = x::security::random_bytes(X_AEAD_NONCE_SIZE);
    std::string sealed(7 + X_AEAD_TAG_SIZE, '\0');
    std::string plain(7, '\0');

    x::security::aead_seal(view(key), view(nonce), view("header"), view("content"), std::as_writable_bytes(std::span(sealed)));
    EXPECT_EQ(sealed, x::security::aead_seal(key, nonce, "header", "content"));
    EXPECT_TRUE(x::security::aead_open(view(key), view(nonce), view("header"), view(sealed), std::as_writable_bytes(std::span(plain))));
    EXPECT_EQ(plain, "content");
}

TEST(aead, SpansOfNothing)
{
    const std::string key = x::security::random_bytes(X_AEAD_KEY_SIZE);
    const std::string nonce = x::security::random_bytes(X_AEAD_NONCE_SIZE);
    std::string sealed(X_AEAD_TAG_SIZE, '\0');

    x::security::aead_seal(view(key), view(nonce), {}, {}, std::as_writable_bytes(std::span(sealed)));
    EXPECT_EQ(sealed, x::security::aead_seal(key, nonce, "", ""));
    EXPECT_TRUE(x::security::aead_open(view(key), view(nonce), {}, view(sealed), {}));
}

TEST(aead, SpansForgedLeaveZeros)
{
    const std::string key = x::security::random_bytes(X_AEAD_KEY_SIZE);
    const std::string nonce = x::security::random_bytes(X_AEAD_NONCE_SIZE);
    std::string sealed = x::security::aead_seal(key, nonce, "header", "content");
    std::string plain(7, 'x');

    sealed.back() ^= 1;
    EXPECT_FALSE(x::security::aead_open(view(key), view(nonce), view("header"), view(sealed), std::as_writable_bytes(std::span(plain))));
    EXPECT_EQ(plain, std::string(7, '\0'));
}

TEST(aead, SpansBadSizes)
{
    const std::string key(X_AEAD_KEY_SIZE, 'k');
    const std::string nonce(X_AEAD_NONCE_SIZE, 'n');
    std::string sealed(7 + X_AEAD_TAG_SIZE, '\0');
    std::string plain(8, '\0');
    const std::span<std::byte> out = std::as_writable_bytes(std::span(sealed));

    EXPECT_THROW(x::security::aead_seal(view("short"), view(nonce), {}, view("content"), out), utils::exception::ErrorException);
    EXPECT_THROW(x::security::aead_seal(view(key), view("short"), {}, view("content"), out), utils::exception::ErrorException);
    EXPECT_THROW(x::security::aead_seal(view(key), view(nonce), {}, view("contents"), out), utils::exception::ErrorException);
    EXPECT_THROW((void)x::security::aead_open(view(key), view(nonce), {}, view(sealed), std::as_writable_bytes(std::span(plain))), utils::exception::ErrorException);
    EXPECT_THROW((void)x::security::aead_open(view(key), view(nonce), {}, view("short"), {}), utils::exception::ErrorException);
}
