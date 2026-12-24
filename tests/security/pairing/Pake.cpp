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
##  @file Pake.cpp

File Description:
##  Unit tests of PakeClient and PakeHost, and of the vendored SPAKE2+ against the vectors of RFC 9383
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/botan/botan_all.h"
#include "x/security/pairing/HostAuth.hpp"
#include "x/testkit/security/checks.hpp"
#include "x/security/pairing/Pake.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <vector>
#include <span>

// RFC 9383, appendix C: P256-SHA256-HKDF-SHA256-HMAC-SHA256
#define X_CONTEXT "SPAKE2+-P256-SHA256-HKDF-SHA256-HMAC-SHA256 Test Vectors"
#define X_W0 "bb8e1bbcf3c48f62c08db243652ae55d3e5586053fca77102994f23ad95491b3"
#define X_W1 "7e945f34d78785b8a3ef44d0df5a1a97d6b3b460409a345ca7830387a74b1dba"
#define X_L "04eb7c9db3d9a9eb1f8adab81b5794c1f13ae3e225efbe91ea487425854c7fc00f00bfedcbd09b2400142d40a14f2064ef31dfaa903b91d1faea7093d835966efd"
#define X_X "d1232c8e8693d02368976c174e2088851b8365d0d79a9eee709c6a05a2fad539"
#define X_SHARE_P "04ef3bd051bf78a2234ec0df197f7828060fe9856503579bb1733009042c15c0c1de127727f418b5966afadfdd95a6e4591d171056b333dab97a79c7193e341727"
#define X_Y "717a72348a182085109c8d3917d6c43d59b224dc6a7fc4f0483232fa6516d8b3"
#define X_SHARE_V "04c0f65da0d11927bdf5d560c69e1d7d939a05b0e88291887d679fcadea75810fb5cc1ca7494db39e82ff2f50665255d76173e09986ab46742c798a9a68437b048"
#define X_CONFIRM_V "9747bcc4f8fe9f63defee53ac9b07876d907d55047e6ff2def2e7529089d3e68"
#define X_CONFIRM_P "926cc713504b9b4d76c9162ded04b5493e89109f6d89462cd33adc46fda27527"
#define X_SHARED "0c5f8ccd1413423a54f6c1fb26ff01534a87f893779c6e68666d772bfd91f3e7"

/* ------------------------------- Pake ------------------------------- */

// The fixed bytes first (the ephemeral scalar of the vector), then the system for the blinding
class VectorRandom final: public Botan::RandomNumberGenerator {
    private:
        std::vector<std::uint8_t> _fixed;
        std::size_t _used = 0;
        Botan::System_RNG _system;

        void fill_bytes_with_input(std::span<std::uint8_t> output, std::span<const std::uint8_t> input) override
        {
            const std::size_t size = std::min(output.size(), this->_fixed.size() - this->_used);

            (void)input;
            std::copy_n(this->_fixed.begin() + static_cast<std::ptrdiff_t>(this->_used), size, output.begin());
            this->_used += size;
            if (size < output.size()) this->_system.randomize(output.subspan(size));
        }

    public:
        std::string name(void) const override {return "vector";};

        void clear(void) override {};

        bool accepts_input(void) const override {return false;};

        bool is_seeded(void) const override {return true;};

        explicit VectorRandom(const std::string& hex): _fixed{Botan::hex_decode(hex)} {};
};

_nodiscard static std::span<const std::uint8_t> bytes_of(std::string_view data)
{
    return {reinterpret_cast<const std::uint8_t *>(data.data()), data.size()};
}

template<typename Container>
_nodiscard static std::string hex_of(const Container& data)
{
    return Botan::hex_encode(data.data(), data.size(), false);
}

TEST(Spake2p, RfcVectors)
{
    const Botan::SPAKE2p::SystemParameters parameters = Botan::SPAKE2p::SystemParameters::rfc9383_p256_sha256();
    const Botan::EC_Scalar w0 = Botan::EC_Scalar::deserialize(parameters.group(), Botan::hex_decode(X_W0)).value();
    const Botan::EC_Scalar w1 = Botan::EC_Scalar::deserialize(parameters.group(), Botan::hex_decode(X_W1)).value();
    const Botan::SPAKE2p::ProverSecret secret = Botan::SPAKE2p::ProverSecret::from_prehashed(w0, w1);
    Botan::System_RNG random;
    const Botan::SPAKE2p::RegistrationRecord record = secret.registration_record(random);

    EXPECT_EQ(hex_of(record.serialize()), std::string(X_W0) + X_L);

    Botan::SPAKE2p::ProverContext prover(parameters, secret, bytes_of("client"), bytes_of("server"), bytes_of(X_CONTEXT));
    Botan::SPAKE2p::VerifierContext verifier(parameters, record, bytes_of("client"), bytes_of("server"), bytes_of(X_CONTEXT));
    VectorRandom first(X_X);
    VectorRandom second(X_Y);
    const std::vector<std::uint8_t> share = prover.generate_message(first);

    EXPECT_EQ(hex_of(share), X_SHARE_P);

    const std::vector<std::uint8_t> answer = verifier.process_message(share, second);

    EXPECT_EQ(hex_of(answer), std::string(X_SHARE_V) + X_CONFIRM_V);

    const std::vector<std::uint8_t> confirmation = prover.process_message(answer, random);

    EXPECT_EQ(hex_of(confirmation), X_CONFIRM_P);
    EXPECT_EQ(hex_of(prover.shared_secret()), X_SHARED);
    EXPECT_NO_THROW(verifier.verify_confirmation(confirmation));
    EXPECT_EQ(hex_of(verifier.shared_secret()), X_SHARED);
}

_nodiscard static x::security::PakeBinding binding(void)
{
    return {"xtest certificate and nonces", "phone", "computer"};
}

TEST(Pake, SameCodeSameKey)
{
    x::security::PakeClient client("482913", binding());
    x::security::PakeHost host("482-913", binding()); // separators are not part of the code
    const x::security::Bytes first = client.start();

    ASSERT_FALSE(first.empty()) << x::security::pake_error_text(client.error());

    const std::optional<x::security::Bytes> answer = host.answer(first);

    ASSERT_TRUE(answer);
    EXPECT_TRUE(host.key().empty()); // nothing before the client proved the code

    const std::optional<x::security::Bytes> confirmation = client.finish(*answer);

    ASSERT_TRUE(confirmation) << x::security::pake_error_text(client.error());
    ASSERT_TRUE(host.confirm(*confirmation));
    EXPECT_EQ(client.key().size(), 32U);
    EXPECT_EQ(client.key(), host.key());
    EXPECT_EQ(host.error(), x::security::PakeError::None);
}

TEST(Pake, WrongCode)
{
    x::security::PakeClient client("482914", binding());
    x::security::PakeHost host("482913", binding());
    const std::optional<x::security::Bytes> answer = host.answer(client.start());

    ASSERT_TRUE(answer);
    EXPECT_FALSE(client.finish(*answer));
    EXPECT_EQ(client.error(), x::security::PakeError::WrongCode);
    EXPECT_TRUE(client.key().empty());
    EXPECT_FALSE(host.confirm(std::string(32, 'a')));
    EXPECT_EQ(host.error(), x::security::PakeError::WrongCode);
    EXPECT_TRUE(host.key().empty());
}

TEST(Pake, PassphraseByteForByte)
{
    for (const std::string_view typed: {"correct horse battery", "Correct Horse Battery ", "CorrectHorseBattery"}) {
        x::security::PakeClient client(typed, binding());
        x::security::PakeHost host("Correct Horse Battery", binding());
        const std::optional<x::security::Bytes> answer = host.answer(client.start());

        ASSERT_TRUE(answer);
        EXPECT_FALSE(client.finish(*answer)) << typed;
        EXPECT_EQ(client.error(), x::security::PakeError::WrongCode);
    }
}

// A man in the middle shows another certificate: the context differs, as with another code
TEST(Pake, OtherBinding)
{
    for (int changed = 0; changed < 3; ++changed) {
        x::security::PakeBinding other = binding();

        (changed == 0 ? other.context : changed == 1 ? other.client : other.host) += "x";

        x::security::PakeClient client("482913", other);
        x::security::PakeHost host("482913", binding());
        const std::optional<x::security::Bytes> answer = host.answer(client.start());

        ASSERT_TRUE(answer);
        EXPECT_FALSE(client.finish(*answer)) << changed;
        EXPECT_EQ(client.error(), x::security::PakeError::WrongCode) << changed;
    }
}

TEST(Pake, BadMessagesAndOrder)
{
    x::security::PakeHost host("482913", binding());

    EXPECT_FALSE(host.answer("not a point"));
    EXPECT_EQ(host.error(), x::security::PakeError::BadMessage);
    EXPECT_FALSE(host.answer("again"));
    EXPECT_EQ(host.error(), x::security::PakeError::Order);
    EXPECT_FALSE(host.confirm("anything"));

    x::security::PakeClient client("482913", binding());

    EXPECT_FALSE(client.finish("too soon"));
    EXPECT_EQ(client.error(), x::security::PakeError::Order);
    ASSERT_FALSE(client.start().empty());
    EXPECT_TRUE(client.start().empty());
    EXPECT_EQ(client.error(), x::security::PakeError::Order);
    EXPECT_FALSE(client.finish("after a second start"));

    x::security::PakeClient other("482913", binding());

    ASSERT_FALSE(other.start().empty());
    EXPECT_FALSE(other.finish("short"));
    EXPECT_EQ(other.error(), x::security::PakeError::BadMessage);
    EXPECT_NE(x::security::pake_error_text(other.error()), "");
}

TEST(Pake, WithHostAuth)
{
    if (!x::security::argon2id_available()) GTEST_SKIP() << "OpenSSL 3.2 needed";

    x::testkit::Sandbox sandbox;
    x::security::PairingCode code(9, std::chrono::seconds(300), x::testkit::fast_cost());
    x::security::DeviceRegistry registry(sandbox.path("registry"));
    x::security::HostAuth authentication("xtest", code, registry, x::security::sha256("certificate"));

    code.configure(6, std::chrono::seconds(120), x::security::CodeKind::Digits);

    const x::security::AuthAttempt attempt{x::security::HostAuth::nonce(), x::security::HostAuth::nonce(), "", "192.168.1.2"};
    x::security::PakeClient client(code.display(), binding());
    const x::security::Bytes first = client.start();
    const std::optional<x::security::CodeTry> tried = authentication.tryCode(attempt);

    ASSERT_TRUE(tried);

    x::security::PakeHost host(tried->code, binding());
    const std::optional<x::security::Bytes> answer = host.answer(first);

    ASSERT_TRUE(answer);

    const std::optional<x::security::Bytes> confirmation = client.finish(*answer);

    ASSERT_TRUE(confirmation);
    ASSERT_TRUE(host.confirm(*confirmation));
    EXPECT_TRUE(authentication.useCode(attempt, *tried, false).accepted);
}

// The answer of the host tells the guess: hanging up without a confirmation is a try too
TEST(Pake, HungUpRunsAreTries)
{
    if (!x::security::argon2id_available()) GTEST_SKIP() << "OpenSSL 3.2 needed";

    x::testkit::Sandbox sandbox;
    x::security::PairingCode code(9, std::chrono::seconds(300), x::testkit::fast_cost());
    x::security::DeviceRegistry registry(sandbox.path("registry"));
    x::security::HostAuth authentication("xtest", code, registry, x::security::sha256("certificate"));

    code.configure(6, std::chrono::seconds(120), x::security::CodeKind::Digits);

    x::security::AuthAttempt attempt{x::security::HostAuth::nonce(), x::security::HostAuth::nonce(), "", ""};

    for (int i = 0; i < 5; ++i) {
        attempt.address = "192.168.1." + std::to_string(i + 2);

        x::security::PakeClient client("000000", binding());
        const std::optional<x::security::CodeTry> tried = authentication.tryCode(attempt);

        ASSERT_TRUE(tried);

        x::security::PakeHost host(tried->code, binding());

        EXPECT_TRUE(host.answer(client.start()));
    }
    attempt.address = "192.168.1.100";
    EXPECT_FALSE(authentication.tryCode(attempt)); // no PakeHost, the right code cannot be tried
    code.rotate();
    EXPECT_TRUE(authentication.tryCode(attempt));
}
