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
##  @file store.cpp

File Description:
##  Unit tests of the store: rights, revocation, lists of other computers
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/xid/Rights.hpp"
#include "x/xid/web.hpp"
#include "devices.hpp"
#include <fstream>

using test::Device;

//----------------------------------------------------------------//
/* PROTOTYPE */
static void believe(Device& by, const Device& computer)
{
    ASSERT_EQ(by.store.grant(computer.identity.certificate(), "computer", {X_XID_SCOPE_HOST, X_XID_SCOPE_TRUST}), computer.identity.id());
}

static void allow(Device& computer, const Device& device, const x::xid::Scopes& scopes)
{
    ASSERT_EQ(computer.store.grant(device.identity.certificate(), "device", scopes), device.identity.id());
}

_nodiscard static x::xid::SignedList list_of(const Device& device)
{
    return device.store.document(device.identity.id()).value_or(x::xid::SignedList{});
}

/* ------------------------------- Store ------------------------------- */

TEST(XidStore, RightsAreThoseGiven)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    const Device phone(sandbox.path("phone"));
    const std::string& id = phone.identity.id();

    EXPECT_EQ(desk.store.state(), x::xid::StoreState::Ok);
    EXPECT_FALSE(desk.store.allows(id, "notes:read"));
    allow(desk, phone, {"notes:read"});
    EXPECT_TRUE(desk.store.allows(id, "notes:read"));
    EXPECT_FALSE(desk.store.allows(id, "notes:write"));
    EXPECT_EQ(desk.store.add(phone.identity.certificate(), "phone", {"mouse:input"}), id);
    EXPECT_TRUE(desk.store.allows(id, "notes:read"));
    EXPECT_TRUE(desk.store.allows(id, "mouse:input"));
    EXPECT_EQ(desk.store.grant(phone.identity.certificate(), "phone", {"mouse:input"}), id);
    EXPECT_FALSE(desk.store.allows(id, "notes:read"));
    EXPECT_EQ(desk.store.grant(desk.identity.certificate(), "me", {"notes:read"}), ""); // never itself
    EXPECT_EQ(desk.store.grant("not a certificate", "x", {"notes:read"}), "");
}

TEST(XidStore, RevokedKeyIsRefusedForEver)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    const Device phone(sandbox.path("phone"));

    allow(desk, phone, {"notes:read"});
    desk.store.revoke(phone.identity.id());
    EXPECT_TRUE(desk.store.revoked(phone.identity.id()));
    EXPECT_FALSE(desk.store.allows(phone.identity.id(), "notes:read"));
    EXPECT_EQ(desk.store.grant(phone.identity.certificate(), "phone", {"notes:read"}), "");
    EXPECT_FALSE(x::xid::Store(desk.identity).allows(phone.identity.id(), "notes:read"));
}

TEST(XidStore, Replaced)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    const Device old(sandbox.path("old"));
    const Device next(sandbox.path("next"));

    allow(desk, old, {"notes:read"});
    EXPECT_FALSE(desk.store.replace(old.identity.id(), next.identity.id())); // not named yet
    allow(desk, next, {"mouse:input"});
    EXPECT_TRUE(desk.store.replace(old.identity.id(), next.identity.id()));
    EXPECT_TRUE(desk.store.allows(next.identity.id(), "notes:read"));
    EXPECT_TRUE(desk.store.allows(next.identity.id(), "mouse:input"));
    EXPECT_TRUE(desk.store.revoked(old.identity.id()));
}

TEST(XidStore, TrustIsOneHop)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device laptop(sandbox.path("laptop"));
    Device other(sandbox.path("other"));
    const Device stranger(sandbox.path("stranger"));

    believe(laptop, desk);
    believe(desk, laptop);
    believe(desk, other);
    EXPECT_TRUE(laptop.store.accept(list_of(desk)));

    const std::optional<x::xid::Device> introduced = laptop.store.device(other.identity.id());

    ASSERT_TRUE(introduced);
    EXPECT_EQ(introduced->introducer, desk.identity.id());
    EXPECT_FALSE(introduced->scopes.contains(X_XID_SCOPE_TRUST));
    allow(other, stranger, {"mouse:input"});
    EXPECT_FALSE(laptop.store.accept(list_of(other)));
    EXPECT_FALSE(laptop.store.allows(stranger.identity.id(), "mouse:input"));
}

TEST(XidStore, ListOfAnIntroducerOnlyNamesComputers)
{
    const x::testkit::Sandbox sandbox;
    Device phone(sandbox.path("phone"));
    Device desk(sandbox.path("desk"));
    const Device laptop(sandbox.path("laptop"));

    ASSERT_FALSE(phone.store.grant(desk.identity.certificate(), "desk", {X_XID_SCOPE_HOST, X_XID_SCOPE_INTRO}).empty());
    allow(desk, laptop, {X_XID_SCOPE_HOST, X_XID_SCOPE_TRUST, "notes:read"});
    EXPECT_TRUE(phone.store.accept(list_of(desk)));
    EXPECT_TRUE(phone.store.allows(laptop.identity.id(), X_XID_SCOPE_HOST));
    EXPECT_FALSE(phone.store.allows(laptop.identity.id(), "notes:read"));
}

TEST(XidStore, ThisComputerWins)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device laptop(sandbox.path("laptop"));
    const Device phone(sandbox.path("phone"));

    believe(desk, laptop);
    allow(laptop, phone, {"notes:read", "mouse:input"});
    EXPECT_TRUE(desk.store.accept(list_of(laptop)));
    EXPECT_TRUE(desk.store.allows(phone.identity.id(), "mouse:input"));
    allow(desk, phone, {"notes:read"}); // a right removed here stays removed
    EXPECT_FALSE(desk.store.allows(phone.identity.id(), "mouse:input"));
}

TEST(XidStore, RevokedInOneApplicationOnly)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device laptop(sandbox.path("laptop"));
    const Device phone(sandbox.path("phone"));
    const std::string& id = phone.identity.id();

    believe(desk, laptop);
    allow(laptop, phone, {"notes:read", "mouse:input", "mouse:clipboard"});
    EXPECT_TRUE(desk.store.accept(list_of(laptop)));
    EXPECT_FALSE(desk.store.drop(id, "desk")); // no right of it
    EXPECT_FALSE(desk.store.dropped(id, "mouse"));
    EXPECT_TRUE(desk.store.drop(id, "mouse")); // named by a linked list only
    EXPECT_TRUE(desk.store.dropped(id, "mouse"));
    EXPECT_FALSE(desk.store.dropped(id, "notes"));
    EXPECT_FALSE(desk.store.drop(id, "mouse"));
    EXPECT_FALSE(desk.store.allows(id, "mouse:input"));
    EXPECT_FALSE(desk.store.allows(id, "mouse:clipboard"));
    EXPECT_TRUE(desk.store.allows(id, "notes:read"));
    allow(laptop, phone, {"notes:read", "mouse:input"}); // still given there
    EXPECT_TRUE(desk.store.accept(list_of(laptop)));
    EXPECT_FALSE(desk.store.allows(id, "mouse:input"));
    EXPECT_TRUE(desk.store.drop(id, "notes")); // named here now, down to nothing
    EXPECT_FALSE(desk.store.allows(id, "notes:read"));
    EXPECT_FALSE(desk.store.allows(id, "mouse:input"));
    EXPECT_FALSE(desk.store.revoked(id)); // may be given rights again
    EXPECT_EQ(desk.store.add(phone.identity.certificate(), "phone", {"mouse:input"}), id); // a new yes
    EXPECT_FALSE(desk.store.dropped(id, "mouse"));
    EXPECT_TRUE(desk.store.dropped(id, "notes"));
    EXPECT_FALSE(desk.store.drop(std::string(64, 'a'), "notes"));
}

TEST(XidStore, RightAddedKeepsThoseOfTheOthers)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device laptop(sandbox.path("laptop"));
    const Device phone(sandbox.path("phone"));
    const std::string& id = phone.identity.id();

    believe(desk, laptop);
    allow(laptop, phone, {"notes:read"});
    EXPECT_TRUE(desk.store.accept(list_of(laptop)));
    EXPECT_EQ(desk.store.add(phone.identity.certificate(), "phone", {"mouse:input"}), id);
    EXPECT_TRUE(desk.store.allows(id, "mouse:input"));
    EXPECT_TRUE(desk.store.allows(id, "notes:read"));
}

TEST(XidStore, RevocationBeatsTheGrantsOfTheOthers)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device laptop(sandbox.path("laptop"));
    Device tower(sandbox.path("tower"));
    const Device phone(sandbox.path("phone"));
    const std::string& id = phone.identity.id();

    believe(laptop, desk);
    believe(laptop, tower);
    for (Device* computer: {&desk, &laptop, &tower}) allow(*computer, phone, {"notes:read"});
    EXPECT_TRUE(laptop.store.accept(list_of(tower)));
    desk.store.revoke(id);
    EXPECT_TRUE(laptop.store.allows(id, "notes:read"));
    EXPECT_TRUE(laptop.store.accept(list_of(desk)));
    EXPECT_FALSE(laptop.store.allows(id, "notes:read")); // whatever the list of the tower still says
    laptop.store.revoke(desk.identity.id());
    EXPECT_FALSE(laptop.store.allows(id, "notes:read")); // stays when the one who revoked is gone
    EXPECT_FALSE(x::xid::Store(laptop.identity).allows(id, "notes:read"));
}

TEST(XidStore, RevocationSurvivesAWriteWhichFails)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device laptop(sandbox.path("laptop"));
    const Device phone(sandbox.path("phone"));
    const std::filesystem::path folder = sandbox.path("laptop/store");

    believe(laptop, desk);
    allow(desk, phone, {"notes:read"});
    allow(laptop, phone, {"notes:read"});
    desk.store.revoke(phone.identity.id());
    std::filesystem::permissions(folder, std::filesystem::perms::owner_write, std::filesystem::perm_options::remove);
    if (std::ofstream(folder / "probe").is_open()) {
        std::filesystem::permissions(folder, std::filesystem::perms::owner_write, std::filesystem::perm_options::add);
        GTEST_SKIP() << "This user or this system writes anywhere";
    }
    EXPECT_THROW((void)laptop.store.accept(list_of(desk)), utils::exception::IException);
    std::filesystem::permissions(folder, std::filesystem::perms::owner_write, std::filesystem::perm_options::add);
    EXPECT_TRUE(laptop.store.accept(list_of(desk))); // not taken for already seen
    EXPECT_FALSE(laptop.store.allows(phone.identity.id(), "notes:read"));
}

TEST(XidStore, OlderListFromTheNetwork)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device laptop(sandbox.path("laptop"));
    const Device phone(sandbox.path("phone"));

    believe(laptop, desk);
    allow(desk, phone, {"notes:read"});

    const x::xid::SignedList before = list_of(desk);

    desk.store.revoke(phone.identity.id());
    EXPECT_TRUE(laptop.store.accept(list_of(desk)));
    EXPECT_FALSE(laptop.store.accept(before));
    EXPECT_FALSE(laptop.store.allows(phone.identity.id(), "notes:read"));
}

TEST(XidStore, OlderListPutBackOnTheDisk)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    const Device phone(sandbox.path("phone"));
    const Device pad(sandbox.path("pad"));

    allow(desk, phone, {"notes:read"});
    allow(desk, pad, {"notes:read"});
    std::filesystem::copy(sandbox.path("desk/store"), sandbox.path("backup"), std::filesystem::copy_options::recursive);
    desk.store.revoke(phone.identity.id());
    std::filesystem::remove_all(sandbox.path("desk/store"));
    std::filesystem::copy(sandbox.path("backup"), sandbox.path("desk/store"), std::filesystem::copy_options::recursive);

    x::xid::Store after(desk.identity);

    EXPECT_EQ(after.state(), x::xid::StoreState::Rollback);
    EXPECT_FALSE(after.own());
    EXPECT_FALSE(after.allows(phone.identity.id(), "notes:read"));
    EXPECT_FALSE(after.allows(pad.identity.id(), "notes:read")); // everyone refused until paired again
    EXPECT_EQ(after.grant(pad.identity.certificate(), "pad", {"notes:read"}), pad.identity.id());
    EXPECT_EQ(after.state(), x::xid::StoreState::Ok);
    EXPECT_TRUE(after.allows(pad.identity.id(), "notes:read"));
    EXPECT_FALSE(after.allows(phone.identity.id(), "notes:read"));
}

TEST(XidStore, AlteredListOnTheDisk)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    const Device phone(sandbox.path("phone"));

    allow(desk, phone, {"notes:read"});

    x::xid::SignedList forged = list_of(desk);
    const std::size_t at = forged.payload.find("notes:read");

    ASSERT_NE(at, std::string::npos);
    forged.payload.replace(at, 10, "mouse:read");
    std::ofstream(sandbox.path("desk/store/" + desk.identity.id() + ".json"), std::ios::binary) << x::xid::list_value(forged).dump();

    x::xid::Store after(desk.identity);

    EXPECT_EQ(after.state(), x::xid::StoreState::Broken);
    EXPECT_FALSE(after.allows(phone.identity.id(), "notes:read"));
    EXPECT_FALSE(after.allows(phone.identity.id(), "mouse:read"));
}

TEST(XidStore, ListOfAStranger)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device stranger(sandbox.path("stranger"));
    const Device friendly(sandbox.path("friend"));

    allow(stranger, friendly, {"mouse:input"});
    EXPECT_FALSE(desk.store.accept(list_of(stranger)));
    EXPECT_FALSE(desk.store.allows(friendly.identity.id(), "mouse:input"));
}

TEST(XidStore, ListBelievedForItsLeaseOnly)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"), std::chrono::seconds{3});
    Device laptop(sandbox.path("laptop"));
    const Device phone(sandbox.path("phone"));

    believe(laptop, desk);
    allow(desk, phone, {"notes:read"});
    EXPECT_TRUE(laptop.store.accept(list_of(desk)));
    EXPECT_TRUE(laptop.store.allows(phone.identity.id(), "notes:read"));
    (void)laptop.store.changed();
    std::this_thread::sleep_for(std::chrono::milliseconds{3500});
    EXPECT_TRUE(laptop.store.changed()); // an end of lease is news
    EXPECT_FALSE(laptop.store.allows(phone.identity.id(), "notes:read"));
    desk.store.renew();
    EXPECT_TRUE(laptop.store.accept(list_of(desk)));
    EXPECT_TRUE(laptop.store.allows(phone.identity.id(), "notes:read"));
}

TEST(XidStore, BrowsersPairedBefore)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));

    desk.store.grantWeb("cookie", "browser", {"notes:read", X_XID_SCOPE_TRUST});
    EXPECT_TRUE(desk.store.allowsWeb("cookie", "notes:read"));
    EXPECT_FALSE(desk.store.allowsWeb("cookie", X_XID_SCOPE_TRUST)); // never a right of xid
    EXPECT_FALSE(desk.store.allowsWeb("other", "notes:read"));
    EXPECT_FALSE(desk.store.allowsWeb("", "notes:read"));
    ASSERT_EQ(desk.store.webDevices().size(), 1U);
    EXPECT_TRUE(desk.store.devices().empty()); // never in a list
    desk.store.revokeWeb(desk.store.webDevices().front().id);
    EXPECT_FALSE(desk.store.allowsWeb("cookie", "notes:read"));
}

TEST(XidStore, OneBrowserForEveryApplication)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    const std::string token = x::xid::new_web_token();
    const std::function<bool(const x::xid::Device&)> yes = [](const x::xid::Device&) {return true;};
    int asked = 0;

    EXPECT_FALSE(x::xid::web_join(desk.store, token, {"mouse:input"}, yes)); // nobody knows it yet
    desk.store.grantWeb(token, "browser", {"notes:read"});
    EXPECT_FALSE(x::xid::web_join(desk.store, token, {"mouse:input"}, [&asked](const x::xid::Device&) {return ++asked == 0;}));
    EXPECT_EQ(asked, 1);
    EXPECT_FALSE(desk.store.allowsWeb(token, "mouse:input"));
    EXPECT_FALSE(x::xid::web_join(desk.store, token, {X_XID_SCOPE_TRUST}, yes));
    EXPECT_TRUE(x::xid::web_join(desk.store, token, {"mouse:input"}, yes));
    EXPECT_TRUE(desk.store.allowsWeb(token, "mouse:input"));
    EXPECT_TRUE(desk.store.allowsWeb(token, "notes:read")); // nothing taken away
    // Removed in one application, the others keep theirs
    ASSERT_EQ(desk.store.webDevices().size(), 1U);
    desk.store.setWebScopes(desk.store.webDevices().front().id, {"notes:read"});
    EXPECT_FALSE(desk.store.allowsWeb(token, "mouse:input"));
    EXPECT_TRUE(desk.store.allowsWeb(token, "notes:read"));
    // Revoked while the user is being asked: the yes gives nothing
    EXPECT_FALSE(x::xid::web_join(desk.store, token, {"mouse:input"}, [&desk](const x::xid::Device& browser) {
        desk.store.revokeWeb(browser.id);
        return true;
    }));
    EXPECT_FALSE(desk.store.allowsWeb(token, "notes:read"));
    EXPECT_FALSE(desk.store.web(token));
}

TEST(XidStore, BrowserRevokedInOneApplicationOnly)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));

    desk.store.grantWeb("cookie", "browser", {"notes:read", "mouse:input"});
    ASSERT_EQ(desk.store.webDevices().size(), 1U);

    const std::string id = desk.store.webDevices().front().id;

    EXPECT_FALSE(desk.store.dropWeb(id, "desk")); // no right of it
    EXPECT_TRUE(desk.store.dropWeb(id, "mouse"));
    EXPECT_FALSE(desk.store.dropWeb(id, "mouse"));
    EXPECT_FALSE(desk.store.allowsWeb("cookie", "mouse:input"));
    EXPECT_TRUE(desk.store.allowsWeb("cookie", "notes:read"));
    EXPECT_TRUE(desk.store.droppedWeb(id, "mouse"));
    EXPECT_FALSE(desk.store.extendWeb("cookie", {"mouse:input"})); // remembered
    EXPECT_FALSE(x::xid::web_join(desk.store, "cookie", {"mouse:input"}, [](const x::xid::Device&) {return true;}));
    EXPECT_TRUE(x::xid::Store(desk.identity).droppedWeb(id, "mouse")); // after a restart too
    desk.store.grantWeb("cookie", "browser", {"mouse:input"}); // a new yes of the application
    EXPECT_FALSE(desk.store.droppedWeb(id, "mouse"));
    EXPECT_TRUE(desk.store.allowsWeb("cookie", "mouse:input"));
    EXPECT_TRUE(desk.store.dropWeb(id, "mouse"));
    EXPECT_TRUE(desk.store.dropWeb(id, "notes")); // nothing left: not shown, the drops stay
    EXPECT_FALSE(desk.store.web("cookie"));
    EXPECT_TRUE(desk.store.webDevices().empty());
    EXPECT_FALSE(desk.store.extendWeb("cookie", {"desk:view"}));
    EXPECT_TRUE(desk.store.droppedWeb(id, "notes"));
    EXPECT_FALSE(desk.store.dropWeb(id, "notes"));
}

TEST(XidStore, CookieOfABrowser)
{
    const std::string token = x::xid::new_web_token();
    const std::string cookie = x::xid::web_set_cookie(token, true);

    EXPECT_TRUE(cookie.starts_with(std::string(X_XID_WEB_COOKIE "=") + token + ";"));
    EXPECT_NE(cookie.find("HttpOnly"), std::string::npos);
    EXPECT_NE(cookie.find("SameSite=Strict"), std::string::npos);
    EXPECT_NE(cookie.find("Secure"), std::string::npos);
    EXPECT_EQ(x::xid::web_set_cookie(token, false).find("Secure"), std::string::npos);
    EXPECT_NE(x::xid::web_clear_cookie(false).find("Max-Age=0;"), std::string::npos);
    EXPECT_THROW((void)x::xid::web_set_cookie("a; Path=/x", false), utils::exception::IException);
}

/* ------------------------------- Rights ------------------------------- */

TEST(XidRights, DeclaredByTheApplications)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    x::xid::Rights rights(desk.store.folder());

    EXPECT_TRUE(rights.list().empty());
    rights.declare("notes", {{"notes:write", "Write"}, {"notes:read", "Read"}});
    rights.declare("mouse", {{"mouse:input", "Move the mouse"}});

    const std::vector<x::xid::Right> declared = x::xid::Rights(desk.store.folder()).list();

    ASSERT_EQ(declared.size(), 3U);
    EXPECT_EQ(declared[0].scope, "mouse:input");
    EXPECT_EQ(declared[1].scope, "notes:read");
    EXPECT_EQ(declared[1].label, "Read");
    rights.declare("notes", {});
    EXPECT_EQ(rights.list().size(), 1U);
    EXPECT_THROW(rights.declare("notes", {{"mouse:input", "Not its own"}}), utils::exception::IException);
    EXPECT_THROW(rights.declare("notes", {{X_XID_SCOPE_TRUST, "Never"}}), utils::exception::IException);
    EXPECT_THROW(rights.declare("xid", {{X_XID_SCOPE_TRUST, "Never"}}), utils::exception::IException);
    EXPECT_TRUE(desk.store.devices().empty()); // nothing given by it
}
