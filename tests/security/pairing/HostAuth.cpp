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
##  @file HostAuth.cpp

File Description:
##  Unit tests of HostAuth
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/pairing/ClientAuth.hpp"
#include "x/security/pairing/HostAuth.hpp"
#include "x/testkit/security/checks.hpp"
#include "x/security/pairing/code.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <memory>

/* ------------------------------- HostAuth ------------------------------- */

class HostAuthTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        std::string _print = x::security::sha256("certificate");
        std::unique_ptr<x::security::PairingCode> _code;
        std::unique_ptr<x::security::DeviceRegistry> _registry;
        std::unique_ptr<x::security::HostAuth> _host;

        void SetUp(void) override
        {
            if (!x::security::argon2id_available()) GTEST_SKIP() << "OpenSSL 3.2 needed";
            this->_code = std::make_unique<x::security::PairingCode>(9, std::chrono::seconds(300), x::testkit::fast_cost());
            this->_registry = std::make_unique<x::security::DeviceRegistry>(this->_sandbox.path("registry"));
            this->_host = std::make_unique<x::security::HostAuth>("xtest", *this->_code, *this->_registry, this->_print);
        }

        _nodiscard x::security::AuthAttempt attempt(const x::security::ClientAuth& client, const std::string& device = "") const {return {x::security::HostAuth::nonce(), client.nonce(), device, "192.168.1.2"};};

        _nodiscard x::security::ClientAuth client(void) const {return x::security::ClientAuth("xtest", this->_print, x::testkit::fast_cost());};
};

TEST_F(HostAuthTest, CodeThenDevice)
{
    x::security::ClientAuth first = this->client();
    const x::security::AuthAttempt attempt = this->attempt(first);
    const x::app::Value challenge = this->_host->challenge(attempt, 3);

    EXPECT_EQ(challenge["t"], "challenge");
    EXPECT_EQ(challenge["v"], 3);
    EXPECT_EQ(challenge["known"], false);

    const std::string shown = this->_code->display();
    const std::optional<x::app::Value> message = first.answer(challenge, shown, "", true);

    ASSERT_TRUE(message);
    EXPECT_EQ((*message)["method"], "proof");

    const x::security::AuthDecision decision = this->_host->verify(attempt, *message);

    ASSERT_TRUE(decision.accepted) << decision.reason;
    EXPECT_EQ(decision.method, x::security::AuthMethod::Proof);
    EXPECT_NE(this->_code->display(), shown); // one use

    x::security::Device device;

    device.name = "Phone";
    device.address = "::ffff:192.168.1.2";

    const x::app::Value identity = this->_host->admit(decision, device);

    ASSERT_TRUE(identity.contains("secret"));
    EXPECT_EQ(device.address, "192.168.1.2");
    EXPECT_FALSE(device.trusted);
    EXPECT_TRUE(first.verify({{"t", "welcome"}, {"proof", decision.proof}}));
    this->_registry->setTrusted(device.id, true);

    x::security::ClientAuth second = this->client();
    const x::security::AuthAttempt again = this->attempt(second, device.id);
    const x::app::Value known = this->_host->challenge(again, 3);

    EXPECT_EQ(known["known"], true);

    const std::optional<x::app::Value> proof = second.answer(known, "", identity["secret"].get<std::string>(), false);

    ASSERT_TRUE(proof);

    const x::security::AuthDecision welcome = this->_host->verify(again, *proof);

    ASSERT_TRUE(welcome.accepted) << welcome.reason;
    EXPECT_EQ(welcome.method, x::security::AuthMethod::Device);
    EXPECT_TRUE(welcome.trusted);
    EXPECT_TRUE(second.verify({{"proof", welcome.proof}}));
    EXPECT_TRUE(this->_host->admit(welcome, device).is_null()); // nothing new to tell
}

TEST_F(HostAuthTest, PlainCode)
{
    const x::security::ClientAuth client = this->client();
    const x::security::AuthDecision decision = this->_host->verify(this->attempt(client), {{"method", "code"}, {"code", this->_code->display()}});

    EXPECT_TRUE(decision.accepted) << decision.reason;
    EXPECT_EQ(decision.method, x::security::AuthMethod::Code);
    EXPECT_TRUE(decision.proof.empty());
}

TEST_F(HostAuthTest, ManInTheMiddle)
{
    x::security::ClientAuth client("xtest", x::security::sha256("another certificate"), x::testkit::fast_cost());
    const x::security::AuthAttempt attempt = this->attempt(client);
    const std::optional<x::app::Value> message = client.answer(this->_host->challenge(attempt, 1), this->_code->display(), "", false);

    ASSERT_TRUE(message);
    EXPECT_FALSE(this->_host->verify(attempt, *message).accepted);
    EXPECT_FALSE(client.verify({{"proof", "00"}}));
}

TEST_F(HostAuthTest, Refused)
{
    const x::security::ClientAuth client = this->client();
    x::security::AuthAttempt attempt = this->attempt(client);

    EXPECT_FALSE(this->_host->verify(attempt, {{"method", "magic"}}).accepted);
    EXPECT_EQ(this->_host->verify(attempt, {{"method", "magic"}}).why, x::security::AuthRefusal::Method);
    EXPECT_EQ(this->_host->verify(attempt, {{"method", "device"}, {"proof", "00"}}).why, x::security::AuthRefusal::Device);
    EXPECT_FALSE(this->_host->verify(attempt, x::app::Value::array()).accepted);
    EXPECT_FALSE(this->_host->verify(attempt, {{"method", "device"}, {"proof", "00"}}).accepted);
    attempt.clientNonce = "short";
    EXPECT_FALSE(this->_host->verify(attempt, {{"method", "code"}, {"code", this->_code->display()}}).accepted);
    EXPECT_TRUE(this->_host->admit({}, *std::make_unique<x::security::Device>()).is_null());
}

TEST_F(HostAuthTest, FloodBansTheAddress)
{
    const x::security::ClientAuth client = this->client();
    const x::security::AuthAttempt attempt = this->attempt(client);
    const std::string shown = this->_code->display();

    for (int i = 0; i < 5; ++i)
        EXPECT_FALSE(this->_host->verify(attempt, {{"method", "code"}, {"code", "000"}}).accepted);
    EXPECT_NE(this->_code->display(), shown);
    ASSERT_TRUE(this->_host->refusal(attempt.address, ""));
    EXPECT_NE(this->_host->refusal(attempt.address, "")->find("banned"), std::string::npos);
    EXPECT_FALSE(this->_host->verify(attempt, {{"method", "code"}, {"code", this->_code->display()}}).accepted);
}

TEST_F(HostAuthTest, Approval)
{
    x::security::AuthDecision unknown;
    x::security::AuthDecision trusted;
    x::security::HostPolicy policy;

    trusted.trusted = true;
    EXPECT_TRUE(this->_host->needsApproval(unknown));
    EXPECT_FALSE(this->_host->needsApproval(trusted));
    policy.approval = x::security::Approval::Always;
    this->_host->configure(policy);
    EXPECT_TRUE(this->_host->needsApproval(trusted));
    policy.approval = x::security::Approval::Never;
    this->_host->configure(policy);
    EXPECT_FALSE(this->_host->needsApproval(unknown));
}

TEST_F(HostAuthTest, CodeLoginDecision)
{
    const x::security::ClientAuth first = this->client();
    const x::security::AuthDecision paired = this->_host->verify(this->attempt(first), {{"method", "code"}, {"code", this->_code->display()}, {"remember", true}});
    x::security::Device phone;

    ASSERT_TRUE(paired.accepted) << paired.reason;
    ASSERT_FALSE(this->_host->admit(paired, phone).is_null());
    this->_registry->setTrusted(phone.id, true);

    for (const bool plain: {true, false}) {
        x::security::ClientAuth other = this->client();
        const x::security::AuthAttempt attempt = this->attempt(other, phone.id);
        const std::string shown = this->_code->display();
        const std::optional<x::app::Value> proof = other.answer(this->_host->challenge(attempt, 1), shown, "", false);

        ASSERT_TRUE(proof);

        const x::security::AuthDecision decision = this->_host->verify(attempt, plain ? x::app::Value({{"method", "code"}, {"code", shown}}) : *proof);

        ASSERT_TRUE(decision.accepted) << decision.reason;
        EXPECT_FALSE(decision.trusted) << plain;
        EXPECT_TRUE(this->_host->needsApproval(decision)) << plain;
    }
}

TEST_F(HostAuthTest, CodeLoginRecord)
{
    const x::security::ClientAuth client = this->client();
    const x::app::Value code = {{"method", "code"}, {"code", this->_code->display()}, {"remember", true}};
    const x::security::AuthDecision paired = this->_host->verify(this->attempt(client), code);
    x::security::HostPolicy policy;
    x::security::Device phone;

    ASSERT_TRUE(paired.accepted) << paired.reason;
    ASSERT_FALSE(this->_host->admit(paired, phone).is_null());
    this->_registry->setTrusted(phone.id, true);

    policy.approval = x::security::Approval::Never;
    this->_host->configure(policy);

    const x::security::AuthDecision kept = this->_host->verify(this->attempt(client, phone.id), {{"method", "code"}, {"code", this->_code->display()}});

    ASSERT_TRUE(kept.accepted) << kept.reason;
    (void)this->_host->admit(kept, phone);
    EXPECT_TRUE(this->_registry->find(phone.id)->trusted);

    policy.approval = x::security::Approval::Untrusted;
    this->_host->configure(policy);

    const x::security::AuthDecision taken = this->_host->verify(this->attempt(client, phone.id), {{"method", "code"}, {"code", this->_code->display()}});

    ASSERT_TRUE(taken.accepted) << taken.reason;
    (void)this->_host->admit(taken, phone);
    EXPECT_FALSE(this->_registry->find(phone.id)->trusted);
    EXPECT_TRUE(this->_registry->find(phone.id)->secret.empty());
}

// An attacker changing of address at each try never reaches the count of one address
TEST_F(HostAuthTest, TriesFromManyAddressesReplaceTheCode)
{
    const x::security::ClientAuth client = this->client();
    x::security::AuthAttempt attempt = this->attempt(client);
    const std::string shown = this->_code->display();
    x::security::HostPolicy policy;

    policy.codeFailures = 5;
    this->_host->configure(policy);
    for (int i = 0; i < 5; ++i) {
        EXPECT_EQ(this->_code->display(), shown);
        attempt.address = "10.0.0." + std::to_string(i);
        EXPECT_FALSE(this->_host->verify(attempt, {{"method", i % 2 == 0 ? "code" : "proof"}, {"code", "000"}, {"proof", "00"}}).accepted);
        EXPECT_FALSE(this->_host->refusal(attempt.address, ""));
    }
    EXPECT_NE(this->_code->display(), shown);
    EXPECT_FALSE(this->_host->verify(attempt, {{"method", "code"}, {"code", shown}}).accepted);
}

TEST_F(HostAuthTest, TriesOfACodeStartAgainWithTheNextOne)
{
    const x::security::ClientAuth client = this->client();
    x::security::AuthAttempt attempt = this->attempt(client);
    x::security::HostPolicy policy;

    policy.codeFailures = 3;
    this->_host->configure(policy);
    for (int i = 0; i < 2; ++i) {
        attempt.address = "10.0.0." + std::to_string(i);
        EXPECT_FALSE(this->_host->verify(attempt, {{"method", "code"}, {"code", "000"}}).accepted);
    }
    this->_code->rotate();

    const std::string shown = this->_code->display();

    for (int i = 2; i < 4; ++i) {
        attempt.address = "10.0.0." + std::to_string(i);
        EXPECT_FALSE(this->_host->verify(attempt, {{"method", "code"}, {"code", "000"}}).accepted);
    }
    // Neither a device proof nor a bad nonce tries the code
    EXPECT_FALSE(this->_host->verify(attempt, {{"method", "device"}, {"proof", "00"}}).accepted);
    attempt.clientNonce = "short";
    EXPECT_FALSE(this->_host->verify(attempt, {{"method", "code"}, {"code", "000"}}).accepted);
    EXPECT_EQ(this->_code->display(), shown);
}

TEST_F(HostAuthTest, CodeLimitByDefault)
{
    const x::security::ClientAuth client = this->client();
    x::security::AuthAttempt attempt = this->attempt(client);
    const std::string shown = this->_code->display();

    for (int i = 0; i < 5; ++i) {
        EXPECT_EQ(this->_code->display(), shown);
        attempt.address = "10.0.0." + std::to_string(i);
        EXPECT_FALSE(this->_host->verify(attempt, {{"method", "code"}, {"code", "000"}}).accepted);
    }
    EXPECT_NE(this->_code->display(), shown);
}

TEST_F(HostAuthTest, TryCodeCountsBeforeTheAnswer)
{
    const x::security::ClientAuth client = this->client();
    x::security::AuthAttempt attempt = this->attempt(client);
    const std::string shown = this->_code->display();

    for (int i = 0; i < 5; ++i) {
        attempt.address = "10.0.0." + std::to_string(i);

        const std::optional<x::security::CodeTry> tried = this->_host->tryCode(attempt);

        ASSERT_TRUE(tried);
        EXPECT_EQ(tried->code, shown);
    }
    attempt.address = "10.0.0.9";
    EXPECT_FALSE(this->_host->tryCode(attempt)); // five tries, then the code is dead
    EXPECT_FALSE(this->_host->refusal(attempt.address, ""));
    this->_code->rotate();
    EXPECT_TRUE(this->_host->tryCode(attempt));
}

// A new code which the user did not ask for gives no try back
TEST_F(HostAuthTest, TryCodeStaysSpentUntilTheUserAsks)
{
    const x::security::ClientAuth client = this->client();
    x::security::AuthAttempt attempt = this->attempt(client);

    this->_code->configure(6, std::chrono::seconds(120), x::security::CodeKind::Digits);
    for (int i = 0; i < 5; ++i) {
        attempt.address = "10.0.0." + std::to_string(i);
        EXPECT_TRUE(this->_host->tryCode(attempt));
    }

    const std::string shown = this->_code->display();

    attempt.address = "10.0.1.1";
    for (int i = 0; i < 5; ++i)
        EXPECT_FALSE(this->_host->verify(attempt, {{"method", "device"}, {"proof", "00"}}).accepted);
    EXPECT_NE(this->_code->display(), shown); // too many failures of one address
    attempt.address = "10.0.1.2";
    EXPECT_FALSE(this->_host->tryCode(attempt));
    for (int i = 0; i < 5; ++i) {
        attempt.address = "10.0.2." + std::to_string(i);
        EXPECT_FALSE(this->_host->verify(attempt, {{"method", "code"}, {"code", "000000"}}).accepted);
    }
    attempt.address = "10.0.1.3";
    EXPECT_FALSE(this->_host->tryCode(attempt));
}

TEST_F(HostAuthTest, TryCodeBansTheAddress)
{
    const x::security::ClientAuth client = this->client();
    const x::security::AuthAttempt attempt = this->attempt(client);

    for (int i = 0; i < 5; ++i)
        EXPECT_TRUE(this->_host->tryCode(attempt));
    EXPECT_FALSE(this->_host->tryCode(attempt));
    ASSERT_TRUE(this->_host->refusal(attempt.address, ""));
}

TEST_F(HostAuthTest, UseCodeAdmitsOneClient)
{
    const x::security::ClientAuth client = this->client();
    const x::security::AuthAttempt attempt = this->attempt(client);
    const std::optional<x::security::CodeTry> tried = this->_host->tryCode(attempt);

    ASSERT_TRUE(tried);

    const x::security::AuthDecision decision = this->_host->useCode(attempt, *tried, true);

    EXPECT_TRUE(decision.accepted) << decision.reason;
    EXPECT_TRUE(decision.remember);
    EXPECT_NE(this->_code->display(), tried->code);
    EXPECT_FALSE(this->_host->useCode(attempt, *tried, false).accepted);
}

TEST_F(HostAuthTest, DigitCodeOnlyThroughThePake)
{
    this->_code->configure(6, std::chrono::seconds(120), x::security::CodeKind::Digits);

    const std::string shown = this->_code->display();
    x::security::ClientAuth client = this->client();
    const x::security::AuthAttempt attempt = this->attempt(client);

    ASSERT_EQ(x::security::normalize_code(shown).size(), 6U);
    EXPECT_EQ(x::security::normalize_code(shown).find_first_not_of("0123456789"), std::string::npos);
    EXPECT_FALSE(client.answer(this->_host->challenge(attempt, 1), shown, "", false));
    EXPECT_FALSE(this->_host->verify(attempt, {{"method", "code"}, {"code", shown}}).accepted);
}
