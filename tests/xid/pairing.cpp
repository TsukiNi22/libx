/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file pairing.cpp

File Description:
##  Unit tests of the pairing window, attacks included
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include "x/security/pairing/Pake.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/testkit/fuzz.hpp"
#include "x/xid/common.hpp"
#include "devices.hpp"

using namespace std::chrono_literals;
using test::Device;

//----------------------------------------------------------------//
/* CLASS */

// A client which speaks the protocol by hand
class Raw {
    private:
        std::optional<x::net::TlsStream> _stream;
        std::string _buffer;

    public:
        _nodiscard inline std::string certificate(void) const {return x::security::to_hex(this->_stream->peer());};
        _nodiscard inline bool open(void) const               {return this->_stream.has_value();};

        bool send(const x::app::Value& message) {return this->_stream && x::xid::detail::send_frame(*this->_stream, message, 5s);};

        _nodiscard std::optional<x::app::Value> receive(void)
        {
            if (!this->_stream) return std::nullopt;
            return x::xid::detail::receive_frame(*this->_stream, this->_buffer, std::chrono::steady_clock::now() + 5s, X_XID_FRAME_MAX);
        };

        Raw(Device& device, const std::uint16_t port)
        {
            std::string error;

            this->_stream = x::net::connect_tls_unpinned("127.0.0.1", port, device.identity.app("xid"), 5s, error);
        };
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard static x::app::Value hello_of(const Device& device)
{
    return {{"v", x::app::Value::array({1})}, {"nonce", x::security::random_id(32)}, {"cert", device.identity.certificate()},
        {"name", "phone"}, {"want", x::app::Value::array()}};
}

_nodiscard static x::security::PakeBinding binding(const Raw& raw, const x::app::Value& hello, const Device& device, const Device& computer)
{
    const x::app::Value context = x::app::Value::array({X_XID_PAIR_DOMAIN, "typed", raw.certificate(), 1, hello});

    return {x::xid::detail::canonical_text(context), device.identity.id(), computer.identity.id()};
}

// What a device signs, over what it saw
_nodiscard static std::string transcript(const std::string& certificate, const x::app::Value& challenge, const x::app::Value& hello)
{
    return x::xid::detail::canonical_text(x::app::Value::array({certificate, challenge.value("nonce", ""), challenge.value("salt", ""), 1, hello}));
}

// Proves the code by hand, up to the message not sent yet. nullopt: the computer refused or does not know the code
_nodiscard static std::optional<x::app::Value> proof_of_code(Raw& raw, const Device& device, const Device& signer, const Device& computer,
    const std::string& code, x::app::Value hello)
{
    x::security::PakeClient pake(code, binding(raw, hello, device, computer));

    hello["pake"] = x::security::to_base64(pake.start());
    if (!raw.send(hello)) return std::nullopt;

    const std::optional<x::app::Value> challenge = raw.receive();

    if (!challenge || challenge->contains("error")) return std::nullopt;

    const std::optional<x::security::Bytes> share = x::security::from_base64(challenge->value("pake", ""));
    const std::optional<x::security::Bytes> confirmation = share ? pake.finish(*share) : std::nullopt;

    if (!confirmation) return std::nullopt;

    const std::string said = transcript(raw.certificate(), *challenge, hello);

    return x::app::Value{{"proof", x::security::to_base64(*confirmation)},
        {"signature", x::security::to_hex(signer.identity.sign(X_XID_PAIR_DOMAIN, said))}};
}

_nodiscard static std::string wrong_code(const std::string& code)
{
    return code == "000000" ? "111111" : "000000";
}

/* ------------------------------- what the user does ------------------------------- */

TEST(XidPairing, Digits)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    x::xid::PairRequest asked;

    x::xid::Rights(desk.store.folder()).declare("notes", {{"notes:read", "Read the notes"}});

    x::xid::Window window(desk.store, test::window_options(), [&asked](const x::xid::PairRequest& request) -> std::optional<x::xid::Scopes> {
        asked = request;
        return x::xid::Scopes{"notes:read"};
    });

    ASSERT_EQ(window.code().size(), static_cast<std::size_t>(X_XID_CODE_DIGITS));
    EXPECT_EQ(window.state(), x::xid::WindowState::Open);

    const x::xid::PairResult result = test::attempt(phone, window, window.code().substr(0, 3) + " " + window.code().substr(3), "", false);

    ASSERT_TRUE(result) << result.message;
    EXPECT_EQ(result.host, desk.identity.id());
    EXPECT_EQ(window.wait(5s), x::xid::WindowState::Paired);
    EXPECT_EQ(window.paired(), phone.identity.id());
    EXPECT_EQ(asked.device, phone.identity.id());
    EXPECT_TRUE(asked.typed);
    ASSERT_EQ(asked.declared.size(), 1U);
    EXPECT_EQ(asked.declared.front().scope, "notes:read");
    EXPECT_TRUE(desk.store.allows(phone.identity.id(), "notes:read"));
    EXPECT_TRUE(phone.store.allows(desk.identity.id(), X_XID_SCOPE_HOST));
    EXPECT_FALSE(phone.store.allows(desk.identity.id(), X_XID_SCOPE_TRUST)); // never by default
}

TEST(XidPairing, QrNamesTheComputer)
{
    if (!x::security::argon2id_available()) GTEST_SKIP() << "No Argon2id in this OpenSSL";

    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    Device attacker(sandbox.path("attacker"));
    x::xid::Window window(desk.store, test::window_options(), test::giving({"notes:read"}));
    const x::xid::Window other(attacker.store, test::window_options(), test::giving({"notes:read"}));
    std::optional<x::xid::PairTarget> target = x::xid::parse_qr(window.qr("127.0.0.1"));

    ASSERT_TRUE(target);
    EXPECT_EQ(target->id, desk.identity.id());
    EXPECT_EQ(target->port, window.port());
    EXPECT_EQ(test::attempt(phone, other, other.qr("127.0.0.1").substr(other.qr("127.0.0.1").rfind('=') + 1), desk.identity.id()).error,
        x::xid::PairError::OtherComputer);
    EXPECT_TRUE(phone.store.devices().empty());

    const x::xid::PairResult result = x::xid::pair(phone.store, *target, {});

    ASSERT_TRUE(result) << result.message;
    EXPECT_TRUE(desk.store.allows(phone.identity.id(), "notes:read"));
}

/* ------------------------------- what an attacker tries ------------------------------- */

TEST(XidPairing, CodeUsedOnce)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    Device attacker(sandbox.path("attacker"));
    const x::xid::Window window(desk.store, test::window_options(), test::giving({"notes:read"}));

    ASSERT_TRUE(test::attempt(phone, window, window.code()));
    EXPECT_FALSE(test::attempt(attacker, window, window.code()));
    EXPECT_FALSE(desk.store.device(attacker.identity.id()));
}

TEST(XidPairing, Expired)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device attacker(sandbox.path("attacker"));
    x::xid::WindowOptions options = test::window_options();

    options.life = 0s;

    x::xid::Window window(desk.store, options, test::giving({"notes:read"}));

    EXPECT_EQ(window.wait(5s), x::xid::WindowState::Expired);
    EXPECT_FALSE(test::attempt(attacker, window, window.code()));
    EXPECT_TRUE(desk.store.devices().empty());
}

TEST(XidPairing, FiveWrongCodesEndTheWindow)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device attacker(sandbox.path("attacker"));
    Device phone(sandbox.path("phone"));
    x::xid::Window window(desk.store, test::window_options(), test::giving({"mouse:input"}));

    for (int i = 0; i < X_XID_WINDOW_TRIES; ++i) {
        EXPECT_EQ(test::attempt(attacker, window, wrong_code(window.code())).error, x::xid::PairError::WrongCode) << i;
    }
    EXPECT_EQ(window.wait(5s), x::xid::WindowState::Spent);
    EXPECT_FALSE(test::attempt(phone, window, window.code()));
    EXPECT_TRUE(desk.store.devices().empty());
}

TEST(XidPairing, SixConnectionsAtOnceAreFiveTries)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device attacker(sandbox.path("attacker"));
    x::xid::Window window(desk.store, test::window_options(), test::giving({"mouse:input"}));
    const x::app::Value hello = hello_of(attacker);
    std::vector<std::unique_ptr<Raw>> clients;
    int answered = 0;

    for (int i = 0; i < X_XID_WINDOW_TRIES + 1; ++i) clients.push_back(std::make_unique<Raw>(attacker, window.port()));
    for (const std::unique_ptr<Raw>& client: clients) {
        x::security::PakeClient pake(wrong_code(window.code()), binding(*client, hello, attacker, desk));
        x::app::Value first = hello;

        first["pake"] = x::security::to_base64(pake.start());
        (void)client->send(first);
    }
    // Each answer of the computer is one guess: never more than the tries, however many ask at once
    for (const std::unique_ptr<Raw>& client: clients) {
        const std::optional<x::app::Value> challenge = client->receive();

        if (challenge && challenge->contains("pake")) ++answered;
    }
    EXPECT_LE(answered, X_XID_WINDOW_TRIES);
}

TEST(XidPairing, ReplayedMessages)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    x::xid::Window window(desk.store, test::window_options(), test::giving({"mouse:input"}));
    const x::app::Value hello = hello_of(phone);
    std::optional<x::app::Value> recorded;
    x::app::Value first = hello;

    {
        Raw raw(phone, window.port()); // seen by the attacker, never delivered
        x::security::PakeClient pake(window.code(), binding(raw, hello, phone, desk));

        first["pake"] = x::security::to_base64(pake.start());
        ASSERT_TRUE(raw.send(first));

        const std::optional<x::app::Value> challenge = raw.receive();

        ASSERT_TRUE(challenge && challenge->contains("pake"));

        const std::optional<x::security::Bytes> confirmation = pake.finish(*x::security::from_base64(challenge->value("pake", "")));

        ASSERT_TRUE(confirmation);
        recorded = x::app::Value{{"proof", x::security::to_base64(*confirmation)},
            {"signature", x::security::to_hex(phone.identity.sign(X_XID_PAIR_DOMAIN, transcript(raw.certificate(), *challenge, first)))}};
    }

    Raw raw(phone, window.port());

    ASSERT_TRUE(raw.send(first));
    ASSERT_TRUE(raw.receive());
    ASSERT_TRUE(raw.send(*recorded));

    const std::optional<x::app::Value> answer = raw.receive();

    ASSERT_TRUE(answer);
    EXPECT_EQ(answer->value("error", ""), "wrong code");
    EXPECT_TRUE(desk.store.devices().empty());
}

TEST(XidPairing, ManInTheMiddle)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    Device attacker(sandbox.path("attacker"));
    x::xid::Window window(desk.store, test::window_options(), test::giving({"mouse:input"}));
    x::net::TlsListener listener("127.0.0.1", 0, attacker.identity.app("xid"));
    // The phone reaches the attacker, which relays everything to the computer under its own certificates
    std::jthread relay([&] {
        std::optional<x::net::TlsStream> victim = listener.accept(10s);
        std::string buffer;

        if (!victim) return;

        std::optional<x::app::Value> hello = x::xid::detail::receive_frame(*victim, buffer, std::chrono::steady_clock::now() + 5s, X_XID_FRAME_MAX);
        Raw raw(attacker, window.port());

        if (!hello) return;
        (*hello)["cert"] = attacker.identity.certificate();
        if (!raw.send(*hello)) return;

        const std::optional<x::app::Value> challenge = raw.receive();

        if (!challenge || !x::xid::detail::send_frame(*victim, *challenge, 5s)) return;

        std::optional<x::app::Value> proof = x::xid::detail::receive_frame(*victim, buffer, std::chrono::steady_clock::now() + 5s, X_XID_FRAME_MAX);

        if (!proof) return;
        (*proof)["signature"] = x::security::to_hex(attacker.identity.sign(X_XID_PAIR_DOMAIN, transcript(raw.certificate(), *challenge, *hello)));
        if (!raw.send(*proof)) return;

        const std::optional<x::app::Value> welcome = raw.receive();

        if (welcome) (void)x::xid::detail::send_frame(*victim, *welcome, 5s);
    });
    const x::xid::PairResult result = x::xid::pair(phone.store, {"127.0.0.1", listener.port(), window.code(), ""}, {});

    relay.join();
    EXPECT_FALSE(result);
    EXPECT_TRUE(desk.store.devices().empty());
    EXPECT_TRUE(phone.store.devices().empty());
}

TEST(XidPairing, ComputerWhichDoesNotKnowTheCode)
{
    const x::testkit::Sandbox sandbox;
    Device phone(sandbox.path("phone"));
    Device attacker(sandbox.path("attacker"));
    x::net::TlsListener listener("127.0.0.1", 0, attacker.identity.app("xid"));
    std::jthread fake([&] {
        std::optional<x::net::TlsStream> victim = listener.accept(10s);
        std::string buffer;

        if (!victim) return;

        const std::optional<x::app::Value> hello = x::xid::detail::receive_frame(*victim, buffer,
            std::chrono::steady_clock::now() + 5s, X_XID_FRAME_MAX);

        if (!hello) return;

        x::security::PakeHost pake("654321", {"made up", phone.identity.id(), attacker.identity.id()});
        const std::optional<x::security::Bytes> share = pake.answer(*x::security::from_base64(hello->value("pake", "")));

        if (!share) return;
        (void)x::xid::detail::send_frame(*victim, {{"v", 1}, {"nonce", x::security::random_id(32)},
            {"salt", x::security::random_id(16)}, {"pake", x::security::to_base64(*share)}}, 5s);
        (void)x::xid::detail::receive_frame(*victim, buffer, std::chrono::steady_clock::now() + 2s, X_XID_FRAME_MAX);
    });
    const x::xid::PairResult result = x::xid::pair(phone.store, {"127.0.0.1", listener.port(), "123456", ""}, {});

    EXPECT_EQ(result.error, x::xid::PairError::WrongCode);
    EXPECT_TRUE(phone.store.devices().empty());
}

TEST(XidPairing, KeyOfSomeoneElse)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    Device attacker(sandbox.path("attacker"));
    x::xid::Window window(desk.store, test::window_options(), test::giving({"mouse:input"}));

    { // the certificate of another device, without its key in TLS
        Raw raw(attacker, window.port());

        ASSERT_TRUE(raw.send(hello_of(phone)));

        const std::optional<x::app::Value> answer = raw.receive();

        EXPECT_TRUE(!answer || answer->contains("error"));
    }

    // Knows the code, signs with a key which is not the one of its certificate
    Raw raw(attacker, window.port());
    const std::optional<x::app::Value> proof = proof_of_code(raw, attacker, phone, desk, window.code(), hello_of(attacker));

    ASSERT_TRUE(proof);
    ASSERT_TRUE(raw.send(*proof));

    const std::optional<x::app::Value> answer = raw.receive();

    EXPECT_TRUE(!answer || answer->contains("error"));
    EXPECT_TRUE(desk.store.devices().empty());
}

TEST(XidPairing, UserSaysNo)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    const x::xid::Window window(desk.store, test::window_options(),
        [](const x::xid::PairRequest&) -> std::optional<x::xid::Scopes> {return std::nullopt;});

    EXPECT_EQ(test::attempt(phone, window, window.code()).error, x::xid::PairError::Refused);
    EXPECT_TRUE(desk.store.devices().empty());
    EXPECT_TRUE(phone.store.devices().empty());
}

TEST(XidPairing, RevokedKeyCannotComeBack)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));

    test::join(phone, desk, {"notes:read"});
    desk.store.revoke(phone.identity.id());

    const x::xid::Window window(desk.store, test::window_options(), test::giving({"notes:read"}));

    EXPECT_FALSE(test::attempt(phone, window, window.code()));
    EXPECT_FALSE(desk.store.allows(phone.identity.id(), "notes:read"));
}

TEST(XidPairing, NoiseDoesNotStopTheWindow)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    const x::xid::Window window(desk.store, test::window_options(), test::giving({"notes:read"}));
    const std::vector<x::app::Value> messages = {x::app::Value::object(), {{"v", 3}}, {{"v", x::app::Value::array({1})}},
        {{"v", x::app::Value::array({1})}, {"nonce", 5}, {"cert", 7}}, {{"v", x::app::Value::array({0})}, {"nonce", ""}, {"cert", ""}}};

    for (const x::app::Value& message: messages) {
        Raw raw(phone, window.port());

        ASSERT_TRUE(raw.send(message));

        const std::optional<x::app::Value> answer = raw.receive();

        EXPECT_TRUE(!answer || answer->contains("error")) << message.dump(); // no older version either
    }
    x::testkit::fuzz({hello_of(phone).dump()}, 100, [&](const std::string& input) {
        const std::optional<x::app::Value> message = x::xid::detail::parse_object(input, X_XID_FRAME_MAX);
        Raw raw(phone, window.port());

        if (message) (void)raw.send(*message);
    });
    EXPECT_TRUE(test::attempt(phone, window, window.code()));
}
