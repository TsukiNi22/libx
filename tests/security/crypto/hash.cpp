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
##  @file hash.cpp

File Description:
##  Unit tests of hash
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/security/checks.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include <gtest/gtest.h>

/* ------------------------------- hash ------------------------------- */

TEST(hash, KnownDigests)
{
    EXPECT_EQ(x::security::to_hex(x::security::sha1("abc")), "a9993e364706816aba3e25717850c26c9cd0d89d");
    EXPECT_EQ(x::security::to_hex(x::security::sha256("abc")), "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    EXPECT_EQ(x::security::to_hex(x::security::hmac_sha256("Jefe", "what do ya want for nothing?")), "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
}

TEST(hash, ConstantEqual)
{
    EXPECT_TRUE(x::security::constant_equal("secret", "secret"));
    EXPECT_FALSE(x::security::constant_equal("secret", "secreT"));
    EXPECT_FALSE(x::security::constant_equal("secret", "secret "));
    EXPECT_FALSE(x::security::constant_equal("", ""));
}

TEST(hash, Argon2id)
{
    if (!x::security::argon2id_available()) GTEST_SKIP() << "OpenSSL 3.2 needed";

    const x::security::Argon2Cost cost = x::testkit::fast_cost();
    const std::string salt(16, 's');
    const std::string key = x::security::argon2id("password", salt, cost);

    EXPECT_EQ(key.size(), 32u);
    EXPECT_EQ(x::security::argon2id("password", salt, cost), key);
    EXPECT_NE(x::security::argon2id("passworD", salt, cost), key);
    EXPECT_NE(x::security::argon2id("password", std::string(16, 't'), cost), key);
    EXPECT_EQ(x::security::argon2id("password", salt, cost, 16).size(), 16u);
}

TEST(hash, Argon2idSaltTooShort)
{
    if (!x::security::argon2id_available()) GTEST_SKIP() << "OpenSSL 3.2 needed";

    try {
        (void)x::security::argon2id("password", "", x::testkit::fast_cost());
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::Encryption);
    }
}

TEST(hash, IncrementalSha256SameAsAtOnce)
{
    const std::string data(200, 'x'); // several blocks of 64 bytes

    for (const std::size_t piece: {std::size_t(1), std::size_t(63), std::size_t(64), std::size_t(65), data.size()}) {
        x::security::Sha256 hash;

        for (std::size_t at = 0; at < data.size(); at += piece)
            hash.update(std::string_view(data).substr(at, piece));
        EXPECT_EQ(hash.digest(), x::security::sha256(data)) << piece;
    }
}

TEST(hash, IncrementalSha256GoesOnAfterADigest)
{
    x::security::Sha256 hash;

    EXPECT_EQ(hash.digest(), x::security::sha256(""));
    hash.update("ab");
    EXPECT_EQ(hash.digest(), x::security::sha256("ab"));
    EXPECT_EQ(hash.digest(), x::security::sha256("ab"));
    hash.update("");
    hash.update("c");
    EXPECT_EQ(hash.digest(), x::security::sha256("abc"));
}

TEST(hash, IncrementalSha256MovedFromThrows)
{
    x::security::Sha256 hash;
    const x::security::Sha256 moved = std::move(hash);

    EXPECT_EQ(moved.digest(), x::security::sha256(""));
    EXPECT_THROW(hash.update("a"), utils::exception::ErrorException);
    EXPECT_THROW((void)hash.digest(), utils::exception::ErrorException);
}
