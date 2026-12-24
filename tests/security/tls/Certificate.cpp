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
##  @file Certificate.cpp

File Description:
##  Unit tests of Certificate
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/tls/Certificate.hpp"
#include "x/testkit/security/checks.hpp"
#include "x/security/crypto/bytes.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <fstream>
#include <string>

/* ------------------------------- Certificate ------------------------------- */

_nodiscard static x::security::CertificateOptions options(void)
{
    x::security::CertificateOptions options;

    options.app = "xtest";
    options.names = {"my.test"};
    options.addresses = {"192.168.1.5"};
    return options;
}

TEST(Certificate, Generated)
{
    const x::security::Identity identity = x::security::generate_identity(options());

    EXPECT_NE(identity.certificate.find("BEGIN CERTIFICATE"), std::string::npos);
    EXPECT_NE(identity.key.find("PRIVATE KEY"), std::string::npos);
    EXPECT_TRUE(x::security::certificate_covers(identity.certificate, "localhost"));
    EXPECT_TRUE(x::security::certificate_covers(identity.certificate, "my.test"));
    EXPECT_FALSE(x::security::certificate_covers(identity.certificate, "other.test"));
    EXPECT_TRUE(x::security::certificate_valid_for(identity.certificate, std::chrono::days(30)));
    EXPECT_FALSE(x::security::certificate_valid_for(identity.certificate, std::chrono::days(3650)));
    EXPECT_EQ(x::security::certificate_fingerprint(identity.certificate).size(), 32u);
}

TEST(Certificate, NotACertificate)
{
    EXPECT_TRUE(x::security::certificate_fingerprint("nothing").empty());
    EXPECT_FALSE(x::security::certificate_valid_for("", std::chrono::seconds(0)));
    EXPECT_FALSE(x::security::certificate_covers("nothing", "localhost"));
}

TEST(Certificate, FingerprintTexts)
{
    const std::string fingerprint("\x01\x02\x03\x04\x05\x06\x07\x08\xab\xcd", 10);

    EXPECT_EQ(x::security::fingerprint_text(std::string("\xab\xcd", 2)), "AB:CD");
    EXPECT_EQ(x::security::fingerprint_short(fingerprint), "0102 0304 0506 0708");
    EXPECT_EQ(x::security::fingerprint_text(""), "");
}

TEST(Certificate, LoadKeepsAndRegenerates)
{
    x::testkit::Sandbox sandbox;
    x::security::Certificate certificate(sandbox.path("tls"));

    certificate.load(options());

    const std::string first = certificate.fingerprint();

    EXPECT_EQ(first.size(), 32u);
    EXPECT_TRUE(x::testkit::exposed_files(certificate.folder()).empty());
    certificate.load(options());
    EXPECT_EQ(certificate.fingerprint(), first);
    certificate.load(options(), true);
    EXPECT_NE(certificate.fingerprint(), first);
}

TEST(Certificate, BrokenKeyReplaced)
{
    x::testkit::Sandbox sandbox;
    x::security::Certificate certificate(sandbox.path("tls"));

    certificate.load(options());

    const std::string first = certificate.fingerprint();

    std::ofstream(sandbox.path("tls/key.pem"), std::ios::trunc) << "broken";
    certificate.load(options());
    EXPECT_NE(certificate.fingerprint(), first);
    EXPECT_NE(certificate.identity().key.find("PRIVATE KEY"), std::string::npos);
}

TEST(Certificate, FingerprintWordsKnownVectors)
{
    // The vectors of BIP-39, the same bytes without their checksum
    EXPECT_EQ(x::security::fingerprint_words(std::string(32, '\0')), "abandon-abandon-abandon-abandon-abandon-abandon");
    EXPECT_EQ(x::security::fingerprint_words(std::string(32, '\x7F')), "legal-winner-thank-year-wave-sausage");
    EXPECT_EQ(x::security::fingerprint_words(std::string(32, '\x80')), "letter-advice-cage-absurd-amount-doctor");
    EXPECT_EQ(x::security::fingerprint_words(std::string(32, '\xFF'), 2), "zoo-zoo");
}

TEST(Certificate, FingerprintWordsListIsBip39)
{
    std::string list;

    for (unsigned int index = 0; index < 2048; ++index) {
        const std::string bits = {static_cast<char>(index >> 3), static_cast<char>((index << 5) & 0xFF)};

        list += x::security::fingerprint_words(bits, 1) + '\n';
    }
    // english.txt of BIP-39
    EXPECT_EQ(x::security::to_hex(x::security::sha256(list)), "2f5eed53a4727b4bf8880d8f3f199efc90e58503646d9ff8eff3a2ed3b24dbda");
}

TEST(Certificate, FingerprintWordsCount)
{
    const std::string fingerprint(32, '\x2A');
    const std::string most = x::security::fingerprint_words(fingerprint, 23);

    EXPECT_EQ(std::count(most.begin(), most.end(), '-'), 22);
    EXPECT_TRUE(x::security::fingerprint_words(fingerprint, 0).empty());
    EXPECT_TRUE(x::security::fingerprint_words("").empty());
    EXPECT_THROW((void)x::security::fingerprint_words(fingerprint, 24), utils::exception::ErrorException);
    EXPECT_THROW((void)x::security::fingerprint_words("abcd", 3), utils::exception::ErrorException);
}
