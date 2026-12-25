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
##  @file upgrade.cpp

File Description:
##  Unit tests of the move of an old pairing
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/security/crypto/random.hpp"
#include "x/security/crypto/hash.hpp"
#include "x/xid/upgrade.hpp"
#include "devices.hpp"

using test::Device;

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard static x::xid::UpgradeBinding binding(const x::security::Bytes& secret)
{
    return {"notes", x::security::sha256("certificate of the application"), secret};
}

// The whole exchange, the user saying yes. false: refused somewhere
_nodiscard static bool exchange(Device& phone, Device& desk, const x::xid::UpgradeBinding& mine, const x::xid::UpgradeBinding& theirs)
{
    x::xid::UpgradeDevice device(phone.store, mine);
    x::xid::UpgradeHost host(desk.store, theirs, {"notes:read", "mouse:input", "xid:trust"});
    const std::optional<x::app::Value> answer = host.answer(device.start());

    if (!answer) return false;

    const std::optional<x::app::Value> proof = device.finish(*answer);

    if (!proof) return false;

    const std::optional<x::xid::UpgradeRequest> request = host.check(*proof);

    if (!request) return false;
    EXPECT_EQ(request->device, phone.identity.id());
    EXPECT_EQ(request->scopes, x::xid::Scopes{"notes:read"}); // of this application only
    return device.done(host.accept());
}

/* ------------------------------- upgrade ------------------------------- */

TEST(XidUpgrade, OldPairingBecomesADevice)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    Device thief(sandbox.path("thief"));
    const x::security::Bytes secret = x::security::random_bytes(32);

    ASSERT_TRUE(exchange(phone, desk, binding(secret), binding(secret)));
    EXPECT_TRUE(desk.store.allows(phone.identity.id(), "notes:read"));
    EXPECT_FALSE(desk.store.allows(phone.identity.id(), "mouse:input"));
    EXPECT_TRUE(phone.store.allows(desk.identity.id(), X_XID_SCOPE_HOST));
    EXPECT_FALSE(exchange(thief, desk, binding(secret), binding(secret))); // one exchange per secret
    EXPECT_FALSE(desk.store.device(thief.identity.id()));
}

TEST(XidUpgrade, Refused)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    const x::security::Bytes secret = x::security::random_bytes(32);
    x::xid::UpgradeBinding other = binding(secret);
    x::xid::UpgradeBinding own = binding(secret);
    x::xid::UpgradeBinding brief = binding(x::security::random_bytes(8));

    EXPECT_FALSE(exchange(phone, desk, binding(x::security::random_bytes(32)), binding(secret)));
    other.fingerprint = x::security::sha256("certificate of someone in the middle");
    EXPECT_FALSE(exchange(phone, desk, other, binding(secret)));
    own.app = "xid";
    EXPECT_FALSE(exchange(phone, desk, own, own));
    EXPECT_FALSE(exchange(phone, desk, brief, brief));
    EXPECT_TRUE(desk.store.devices().empty());
    EXPECT_TRUE(phone.store.devices().empty());
    desk.store.revoke(phone.identity.id());
    EXPECT_FALSE(exchange(phone, desk, binding(secret), binding(secret)));
}

TEST(XidUpgrade, PairingsStillToClose)
{
    const x::testkit::Sandbox sandbox;
    x::xid::OldPairings pairings(sandbox.path("desk"));

    std::filesystem::create_directories(sandbox.path("desk"));
    pairings.publish("notes", {{"notes", "one", "phone", 1}, {"notes", "two", "pad", 2}});
    ASSERT_EQ(pairings.list().size(), 2U);
    EXPECT_TRUE(pairings.closed("notes").empty());
    pairings.close("notes", "one");
    EXPECT_EQ(pairings.closed("notes"), std::vector<std::string>{"one"});
    EXPECT_TRUE(pairings.closed("mouse").empty());
    pairings.publish("notes", {{"notes", "two", "pad", 2}});
    ASSERT_EQ(pairings.list().size(), 1U);
    EXPECT_EQ(pairings.list().front().record, "two");
}
