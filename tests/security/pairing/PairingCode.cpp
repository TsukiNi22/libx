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
##  @file PairingCode.cpp

File Description:
##  Unit tests of PairingCode
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/security/pairing/PairingCode.hpp"
#include "x/testkit/security/checks.hpp"
#include "x/security/pairing/code.hpp"
#include "x/security/crypto/hash.hpp"
#include <gtest/gtest.h>

/* ------------------------------- PairingCode ------------------------------- */

class PairingCodeTest: public ::testing::Test {
    protected:
        std::chrono::system_clock::time_point _time{std::chrono::seconds(1000)};
        x::security::PairingCode _code{9, std::chrono::seconds(300), x::testkit::fast_cost(), [this] {return this->_time;}};

        void SetUp(void) override
        {
            if (!x::security::argon2id_available()) GTEST_SKIP() << "OpenSSL 3.2 needed";
        }
};

TEST_F(PairingCodeTest, Plain)
{
    EXPECT_TRUE(this->_code.checkPlain(this->_code.display()));
    EXPECT_TRUE(this->_code.checkPlain(x::security::normalize_code(this->_code.display())));
    EXPECT_FALSE(this->_code.checkPlain("000-000-000-0"));
    EXPECT_FALSE(this->_code.checkPlain(""));
    EXPECT_FALSE(this->_code.checkPlain(std::string(1000, '-') + this->_code.display()));
}

TEST_F(PairingCodeTest, Proof)
{
    const std::string key = x::security::argon2id(x::security::normalize_code(this->_code.display()), this->_code.salt(), x::testkit::fast_cost());

    EXPECT_EQ(this->_code.salt().size(), 16u);
    EXPECT_TRUE(this->_code.checkProof("transcript", x::security::hmac_sha256(key, "transcript")));
    EXPECT_FALSE(this->_code.checkProof("other", x::security::hmac_sha256(key, "transcript")));
    EXPECT_FALSE(this->_code.checkProof("transcript", ""));
    EXPECT_EQ(this->_code.serverProof("server"), x::security::hmac_sha256(key, "server"));
}

TEST_F(PairingCodeTest, Expiry)
{
    const std::string first = this->_code.display();

    EXPECT_EQ(this->_code.secondsLeft(), 300);
    EXPECT_FALSE(this->_code.refresh());
    this->_time += std::chrono::seconds(301);
    EXPECT_FALSE(this->_code.checkPlain(first));
    EXPECT_NE(this->_code.display(), first);
    EXPECT_EQ(this->_code.secondsLeft(), 300);
}

TEST_F(PairingCodeTest, Bounds)
{
    this->_code.configure(3, std::chrono::seconds(0));
    EXPECT_EQ(this->_code.display().size(), 7u); // 6 characters
    EXPECT_EQ(this->_code.secondsLeft(), -1);
    this->_time += std::chrono::hours(24);
    EXPECT_FALSE(this->_code.refresh());
    this->_code.configure(100, std::chrono::seconds(-5));
    EXPECT_EQ(x::security::normalize_code(this->_code.display()).size(), 32u);
    EXPECT_EQ(this->_code.secondsLeft(), -1);
}

TEST_F(PairingCodeTest, Listener)
{
    std::string shown;

    this->_code.setListener([&shown](const std::string& code) {shown = code;});
    this->_code.rotate();
    EXPECT_EQ(shown, this->_code.display());
}
