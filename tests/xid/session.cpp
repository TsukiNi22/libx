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
##  @file session.cpp

File Description:
##  Unit tests of the sessions between devices
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/xid/common.hpp"
#include "devices.hpp"

using namespace std::chrono_literals;
using test::Device;
using test::App;

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard static x::xid::Scopes computer_rights(void)
{
    return {X_XID_SCOPE_HOST, X_XID_SCOPE_TRUST, "notes:read"};
}

// Whether the server lets in a client showing this, and answers to its greeting
_nodiscard static bool let_in(const x::security::Identity& shown, const App& app)
{
    std::string error;
    std::string buffer;
    std::optional<x::net::TlsStream> stream = x::net::connect_tls_unpinned("127.0.0.1", app.port(), shown, 5s, error);

    if (!stream || !x::xid::detail::send_frame(*stream, {{"versions", x::app::Value::object()}}, 5s)) return false;

    const std::optional<x::app::Value> answer = x::xid::detail::receive_frame(*stream, buffer,
        std::chrono::steady_clock::now() + 8s, X_XID_FRAME_MAX);

    return answer && answer->contains("versions");
}

/* ------------------------------- what the user does ------------------------------- */

TEST(XidSession, PairedOnceTwoApplicationsTwoRights)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    Device pad(sandbox.path("pad"));
    const App notes(desk, "notes");
    const App mouse(desk, "mouse");

    EXPECT_FALSE(test::can(phone, desk, notes, "read"));
    test::join(phone, desk, {"notes:read"});
    test::join(pad, desk, {"notes:read", "mouse:input"});
    EXPECT_TRUE(test::can(phone, desk, notes, "read"));
    EXPECT_FALSE(test::can(phone, desk, notes, "write"));
    EXPECT_FALSE(test::can(phone, desk, mouse, "input"));
    EXPECT_TRUE(test::can(pad, desk, notes, "read"));
    EXPECT_TRUE(test::can(pad, desk, mouse, "input"));
    // More rights, no new pairing
    ASSERT_EQ(desk.store.add(phone.identity.certificate(), "phone", {"mouse:input"}), phone.identity.id());
    EXPECT_TRUE(test::can(phone, desk, mouse, "input"));
}

TEST(XidSession, RevocationCutsAtOnceAndAfterARestart)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));

    test::join(phone, desk, {"notes:read"});
    {
        const App notes(desk, "notes");
        std::optional<x::xid::Connection> live = test::link(phone, desk, notes);

        ASSERT_TRUE(live);
        EXPECT_TRUE(live->ask("read", 5s));
        desk.store.revoke(phone.identity.id());
        EXPECT_FALSE(live->ask("read", 5s));
        EXPECT_FALSE(test::can(phone, desk, notes, "read"));
    }

    const App notes(desk, "notes");

    EXPECT_FALSE(test::can(phone, desk, notes, "read"));
}

TEST(XidSession, RevokedInOneApplication)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    const App notes(desk, "notes");
    const App mouse(desk, "mouse");

    test::join(phone, desk, {"notes:read", "mouse:input"});
    EXPECT_TRUE(desk.store.drop(phone.identity.id(), "mouse"));
    EXPECT_FALSE(test::link(phone, desk, mouse));
    EXPECT_TRUE(test::can(phone, desk, notes, "read"));
}

TEST(XidSession, MessageSentAsSoonAsAccepted)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));

    test::join(phone, desk, {"notes:read"});

    x::xid::Server server(desk.store, "notes", "127.0.0.1", 0);
    std::jthread computer([&server](const std::stop_token& stop) {
        while (!stop.stop_requested()) {
            std::optional<x::xid::Connection> accepted = server.accept(50ms);

            if (!accepted) continue;
            (void)accepted->send({{"hello", 1}}, 5s);
            while (!stop.stop_requested() && !accepted->closed()) (void)accepted->receive(50ms);
        }
    });
    x::xid::LinkError error = x::xid::LinkError::None;
    std::optional<x::xid::Connection> connection = x::xid::connect(phone.store, "notes", desk.identity.id(), "127.0.0.1", server.port(), 5s, error);

    ASSERT_TRUE(connection);

    const std::optional<x::app::Value> message = connection->receive(5s);

    ASSERT_TRUE(message);
    EXPECT_TRUE(message->contains("hello"));
}

TEST(XidSession, ComputerNotPaired)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    const App notes(desk, "notes");
    x::xid::LinkError error = x::xid::LinkError::None;

    EXPECT_FALSE(x::xid::connect(phone.store, "notes", desk.identity.id(), "127.0.0.1", notes.port(), 5s, error));
    EXPECT_EQ(error, x::xid::LinkError::NotPaired);
}

/* ------------------------------- computers which believe each other ------------------------------- */

TEST(XidSession, RevocationReachesAComputerWhichWasOff)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device laptop(sandbox.path("laptop"));
    Device phone(sandbox.path("phone"));
    Device pad(sandbox.path("pad"));
    std::optional<App> notes(std::in_place, desk, "notes");
    std::optional<App> other(std::in_place, laptop, "notes");

    test::join(laptop, desk, computer_rights());
    test::join(phone, desk, {"notes:read"});
    test::join(pad, desk, {"notes:read"});
    (void)test::link(laptop, desk, *notes); // the laptop hears of the phone
    EXPECT_TRUE(test::can(phone, desk, *notes, "read")); // the phone hears of the laptop
    EXPECT_TRUE(test::can(phone, laptop, *other, "read"));

    other.reset();
    desk.store.revoke(phone.identity.id());
    other.emplace(laptop, "notes");
    EXPECT_TRUE(test::can(phone, laptop, *other, "read")); // known limit: no news yet, the lease bounds it
    EXPECT_TRUE(test::can(pad, desk, *notes, "read")); // the pad gets the news
    notes.reset(); // the desk is off from now on
    EXPECT_TRUE(test::can(pad, laptop, *other, "read")); // and carries them
    EXPECT_FALSE(test::can(phone, laptop, *other, "read"));
}

TEST(XidSession, LostComputer)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device laptop(sandbox.path("laptop"));
    Device phone(sandbox.path("phone"));
    const App notes(desk, "notes");
    const App other(laptop, "notes");

    test::join(laptop, desk, computer_rights());
    test::join(phone, desk, {"notes:read"});
    (void)test::link(laptop, desk, notes);
    EXPECT_TRUE(test::can(phone, desk, notes, "read"));
    EXPECT_TRUE(test::can(phone, laptop, other, "read"));
    laptop.store.revoke(desk.identity.id());
    EXPECT_FALSE(test::can(phone, laptop, other, "read")); // its grants end with it
    EXPECT_FALSE(test::link(desk, laptop, other));
}

/* ------------------------------- what an attacker tries ------------------------------- */

TEST(XidSession, KeyOfAnApplicationOpensItOnly)
{
    const x::testkit::Sandbox sandbox;
    Device desk(sandbox.path("desk"));
    Device phone(sandbox.path("phone"));
    Device thief(sandbox.path("thief"));
    const App notes(desk, "notes");
    const App mouse(desk, "mouse");

    test::join(phone, desk, {"notes:read", "mouse:input"});
    EXPECT_TRUE(let_in(phone.identity.app("notes"), notes));
    EXPECT_FALSE(let_in(phone.identity.app("notes"), mouse));
    EXPECT_FALSE(let_in(thief.identity.app("notes"), notes));
}
