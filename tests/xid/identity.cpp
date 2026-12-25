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
##  @file identity.cpp

File Description:
##  Unit tests of the identity and the signed lists
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "x/xid/Identity.hpp"
#include "x/testkit/fuzz.hpp"
#include "x/xid/lists.hpp"
#include "devices.hpp"
#include <fstream>

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard static std::vector<std::string> certificates(const std::string& bundle)
{
    constexpr std::string_view end = "-----END CERTIFICATE-----\n";
    std::vector<std::string> found;
    std::size_t from = 0;

    for (std::size_t at = bundle.find(end); at != std::string::npos; at = bundle.find(end, from)) {
        found.push_back(bundle.substr(from, at + end.size() - from));
        from = at + end.size();
    }
    return found;
}

/* ------------------------------- Identity ------------------------------- */

TEST(XidIdentity, KeptFromOneRunToTheNext)
{
    const x::testkit::Sandbox sandbox;
    std::string id;

    {
        const x::xid::Identity identity(sandbox.path("desk"), false);

        id = identity.id();
        EXPECT_EQ(id.size(), 64U);
        EXPECT_EQ(x::xid::device_id(identity.certificate()), id);
    }
    EXPECT_EQ(x::xid::Identity(sandbox.path("desk"), false).id(), id);
    EXPECT_NE(x::xid::Identity(sandbox.path("laptop"), false).id(), id);
}

TEST(XidIdentity, SignatureBoundToItsDomain)
{
    const x::testkit::Sandbox sandbox;
    const x::xid::Identity identity(sandbox.path("desk"), false);
    const x::security::Bytes signature = identity.sign("one", "data");

    EXPECT_TRUE(x::xid::verify_signature(identity.certificate(), "one", "data", signature));
    EXPECT_FALSE(x::xid::verify_signature(identity.certificate(), "two", "data", signature));
    EXPECT_FALSE(x::xid::verify_signature(identity.certificate(), "one", "other", signature));
}

TEST(XidIdentity, CertificateOfOneApplication)
{
    const x::testkit::Sandbox sandbox;
    x::xid::Identity phone(sandbox.path("phone"), false);
    x::xid::Identity thief(sandbox.path("thief"), false);
    const std::vector<std::string> chain = certificates(phone.app("notes").certificate);
    const std::vector<std::string> other = certificates(thief.app("notes").certificate);

    ASSERT_EQ(chain.size(), 2U);
    ASSERT_EQ(other.size(), 2U);
    EXPECT_EQ(x::xid::app_device(chain, "notes"), phone.id());
    EXPECT_EQ(x::xid::app_device(chain, "mouse"), std::nullopt); // the key of one application opens it only
    EXPECT_EQ(x::xid::app_device({other[0], chain[1]}, "notes"), std::nullopt); // under the certificate of another
    EXPECT_EQ(x::xid::app_device({chain[0]}, "notes"), std::nullopt);
    EXPECT_EQ(x::xid::app_device({chain[1], chain[1]}, "notes"), std::nullopt);
    EXPECT_EQ(x::xid::device_id(chain[0]), ""); // not a certificate of a device
}

TEST(XidIdentity, NamesOfApplications)
{
    const x::testkit::Sandbox sandbox;
    x::xid::Identity identity(sandbox.path("desk"), false);

    EXPECT_TRUE(x::xid::valid_app_name("notes-2"));
    EXPECT_FALSE(x::xid::valid_app_name(""));
    EXPECT_FALSE(x::xid::valid_app_name("../notes"));
    EXPECT_FALSE(x::xid::valid_app_name(std::string(X_XID_APP_NAME_MAX + 1, 'a')));
    EXPECT_THROW((void)identity.app("../notes"), utils::exception::IException);
}

#ifndef _WIN32
    TEST(XidIdentity, PrivateFiles)
    {
        const x::testkit::Sandbox sandbox;
        x::xid::Identity identity(sandbox.path("desk"), false);

        (void)identity.app("notes");
        for (const std::filesystem::directory_entry& entry: std::filesystem::recursive_directory_iterator(sandbox.path("desk"))) {
            if (!entry.is_regular_file() || entry.file_size() == 0) continue; // the locks are empty
            EXPECT_EQ(entry.status().permissions() & (std::filesystem::perms::group_all | std::filesystem::perms::others_all),
                std::filesystem::perms::none) << entry.path();
        }
    }
#endif

/* ------------------------------- lists ------------------------------- */

TEST(XidLists, Names)
{
    EXPECT_TRUE(x::xid::valid_scope("notes:read"));
    EXPECT_FALSE(x::xid::valid_scope("notes"));
    EXPECT_FALSE(x::xid::valid_scope("notes:"));
    EXPECT_FALSE(x::xid::valid_scope(":read"));
    EXPECT_FALSE(x::xid::valid_scope("Notes:read"));
    EXPECT_EQ(x::xid::scope_of("notes", "read"), "notes:read");
    EXPECT_EQ(x::xid::clean_name("a\nb\x07"), x::xid::clean_name(x::xid::clean_name("a\nb\x07")));
    EXPECT_EQ(x::xid::clean_name("a\nb").find('\n'), std::string::npos);
    EXPECT_LE(x::xid::clean_name(std::string(500, 'a')).size(), static_cast<std::size_t>(X_XID_NAME_MAX));
}

TEST(XidLists, SignedByItsIssuerOnly)
{
    const x::testkit::Sandbox sandbox;
    test::Device desk(sandbox.path("desk"));
    const test::Device other(sandbox.path("other"));
    const std::optional<x::xid::SignedList> document = desk.store.document(desk.identity.id());

    ASSERT_TRUE(document);
    EXPECT_TRUE(x::xid::open_list(*document, desk.identity.certificate()));
    EXPECT_FALSE(x::xid::open_list(*document, other.identity.certificate()));

    const std::optional<x::xid::SignedList> carried = x::xid::list_from(x::xid::list_value(*document));

    ASSERT_TRUE(carried);
    EXPECT_EQ(carried->payload, document->payload);
    EXPECT_EQ(carried->signature, document->signature);

    for (std::size_t at = 0; at < document->payload.size(); at += 7) {
        x::xid::SignedList altered = *document;

        altered.payload[at] = static_cast<char>(altered.payload[at] ^ 1);
        EXPECT_FALSE(x::xid::open_list(altered, desk.identity.certificate())) << at;
    }
}

TEST(XidLists, Noise)
{
    const x::testkit::Sandbox sandbox;
    test::Device desk(sandbox.path("desk"));
    test::Device laptop(sandbox.path("laptop"));
    const std::optional<x::xid::SignedList> document = desk.store.document(desk.identity.id());

    ASSERT_TRUE(document);
    ASSERT_FALSE(laptop.store.grant(desk.identity.certificate(), "desk", {X_XID_SCOPE_TRUST}).empty());
    x::testkit::fuzz({document->payload}, 500, [&](const std::string& input) {
        EXPECT_FALSE(input != document->payload && laptop.store.accept({input, document->signature}));
    });
    x::testkit::fuzz({"xid:1?a=127.0.0.1:4000&h=" + desk.identity.id() + "&c=ABCDEFGHJKMNPQRSTVWXYZ0123"}, 2000,
        [](const std::string& input) {(void)x::xid::parse_qr(input);});
    x::testkit::fuzz({desk.identity.certificate()}, 500, [](const std::string& input) {
        (void)x::xid::device_id(input);
        (void)x::xid::app_device({input, input}, "notes");
    });
}
