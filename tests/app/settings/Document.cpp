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
##  @file Document.cpp

File Description:
##  Unit tests of Document
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/settings/Document.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include "x/testkit/fuzz.hpp"
#include <gtest/gtest.h>
#include <functional>
#include <random>

static const std::string TOML = R"(# Settings of the application
name = "demo"   # shown in the title
ratio = 1.5
list = [
    1, # one
    2,
]

# Network
[net]
port = 4000 # keep this comment
"a key" = true
inline = { x = 1, y = 2 }

[net.tls]
enabled = false

[[peer]]
host = "a"
)";

// The file of a text, loaded
static x::app::Document load(const x::testkit::Sandbox& sandbox, const std::string& name, const std::string& text)
{
    x::app::write_file(sandbox.path(name), text);
    x::app::Document document(sandbox.path(name));
    EXPECT_TRUE(document.load());
    return document;
}

// What a new reader of the file gets
static x::app::Value reread(const x::app::Document& document)
{
    x::app::Document other(document.file());
    EXPECT_TRUE(other.load());
    return other.values();
}

/* ------------------------------- Document ------------------------------- */

TEST(Document, MissingFile)
{
    x::testkit::Sandbox sandbox;
    x::app::Document document(sandbox.path("none.toml"));

    EXPECT_FALSE(document.load());
    EXPECT_EQ(document.get<int>("a", 7), 7);
    document.set("net.port", 12);
    document.save();
    EXPECT_EQ(x::app::read_file(document.file()), "\n[net]\nport = 12\n");
}

TEST(Document, JsonKeepsUnknownKeys)
{
    x::testkit::Sandbox sandbox;
    x::app::Document document = load(sandbox, "config.json", R"({"future": {"a": [1]}, "port": 1})");

    document.set("port", 2);
    document.save();
    EXPECT_EQ(reread(document), (x::app::Value{{"future", {{"a", {1}}}}, {"port", 2}}));
    EXPECT_TRUE(x::app::read_file(document.file())->starts_with("{\n    \"future\""));
}

TEST(Document, TypedGet)
{
    x::testkit::Sandbox sandbox;
    x::app::Document document = load(sandbox, "config.json", R"({"port": 70000, "name": "x", "on": 1, "ratio": 2})");

    EXPECT_EQ(document.get<std::uint16_t>("port", 80), 80); // out of range
    EXPECT_EQ(document.get<int>("port", 80), 70000);
    EXPECT_EQ(document.get("name", "none"), "x");
    EXPECT_EQ(document.get<int>("name", 3), 3);
    EXPECT_EQ(document.get<bool>("on", false), false); // a number is not a bool
    EXPECT_DOUBLE_EQ(document.get<double>("ratio", 0.0), 2.0);
    EXPECT_EQ(document.get<int>("name.deeper", 5), 5);
}

TEST(Document, Erase)
{
    x::testkit::Sandbox sandbox;
    x::app::Document document = load(sandbox, "config.toml", TOML);

    EXPECT_TRUE(document.erase("name"));
    EXPECT_TRUE(document.erase("net.port"));
    EXPECT_FALSE(document.erase("net.nothing"));
    EXPECT_FALSE(document.erase("nothing.at.all"));
    document.save();

    const std::string text = *x::app::read_file(document.file());
    EXPECT_EQ(text.find("name ="), std::string::npos);
    EXPECT_EQ(text.find("port"), std::string::npos);
    EXPECT_NE(text.find("# Network\n[net]\n\"a key\" = true\n"), std::string::npos);
    EXPECT_EQ(reread(document), document.values());
}

TEST(Document, TomlEditedInPlace)
{
    x::testkit::Sandbox sandbox;
    x::app::Document document = load(sandbox, "config.toml", TOML);
    std::string expected = TOML;
    const std::function<void(const std::string&, const std::string&)> replace = [&expected](const std::string& from, const std::string& to) {
        expected.replace(expected.find(from), from.size(), to);
    };

    document.set("name", "other \"one\"");
    document.set("net.port", 5000);
    document.set("net.tls.enabled", true);
    document.set("net.tls.cert", "c.pem");
    document.set("list", std::vector<int>{3});
    document.set("added", 1);
    document.save();

    (void)replace("name = \"demo\"", "name = \"other \\\"one\\\"\"");
    (void)replace("[\n    1, # one\n    2,\n]\n", "[3]\nadded = 1\n");
    (void)replace("port = 4000", "port = 5000");
    (void)replace("enabled = false\n", "enabled = true\ncert = \"c.pem\"\n");
    EXPECT_EQ(*x::app::read_file(document.file()), expected);
    EXPECT_EQ(reread(document), document.values());
    EXPECT_FALSE(std::filesystem::exists(sandbox.path("config.toml.bak")));
}

TEST(Document, TomlNewSection)
{
    x::testkit::Sandbox sandbox;
    x::app::Document document = load(sandbox, "config.toml", "# only a comment\n[a.b]\nc = 1\n");

    document.set("a.d", 2); // [a] has no header of its own
    document.set("e.f", "g");
    document.set("root", true);
    document.save();
    EXPECT_EQ(reread(document), document.values());
    EXPECT_TRUE(x::app::read_file(document.file())->starts_with("# only a comment\n"));
}

TEST(Document, TomlUnchangedNotWritten)
{
    x::testkit::Sandbox sandbox;
    x::app::Document document = load(sandbox, "config.toml", TOML);

    std::filesystem::remove(document.file());
    document.save();
    EXPECT_FALSE(std::filesystem::exists(document.file()));
}

TEST(Document, TomlFallbackKeepsACopy)
{
    x::testkit::Sandbox sandbox;
    x::app::Document document = load(sandbox, "config.toml", TOML);

    document.values()["peer"][0]["host"] = "b"; // an array of tables is not edited in place
    document.save();
    EXPECT_EQ(reread(document), document.values());
    EXPECT_EQ(x::app::read_file(sandbox.path("config.toml.bak")), TOML);
}

TEST(Document, InvalidNeverOverwritten)
{
    x::testkit::Sandbox sandbox;

    for (const std::string name: {"bad.toml", "bad.json"}) {
        x::app::write_file(sandbox.path(name), "{ not valid");
        x::app::Document document(sandbox.path(name));

        try {
            (void)document.load();
            FAIL() << "Expected an exception: " << name;
        } catch (const utils::exception::IException& e) {
            EXPECT_EQ(e.getCode(), utils::exception::InternalCode::Parser);
        }
        document.set("a", 1);
        EXPECT_THROW(document.save(), utils::exception::IException);
        EXPECT_EQ(x::app::read_file(document.file()), "{ not valid");
    }
}

TEST(Document, JsonNotAnObject)
{
    x::testkit::Sandbox sandbox;

    x::app::write_file(sandbox.path("list.json"), "[1]");
    x::app::Document document(sandbox.path("list.json"));
    EXPECT_THROW((void)document.load(), utils::exception::IException);
}

// Parsers: whatever the file holds, load() succeeds or throws a libutils exception
TEST(Document, FuzzLoad)
{
    x::testkit::Sandbox sandbox;

    for (const auto &[name, seed]: std::vector<std::pair<std::string, std::string>>{{"f.toml", TOML}, {"f.json", R"({"a": {"b": [1, "c", null]}})"}}) {
        x::testkit::fuzz({seed}, 1500, [&](const std::string& input) {
            x::app::write_file(sandbox.path(name), input);
            x::app::Document document(sandbox.path(name));
            try {
                (void)document.load();
            } catch (const utils::exception::IException&) {
                return;
            }
            // A valid file, changed and saved, reads back
            document.set("fuzzed.key", 1);
            document.values().erase("name");
            document.save();
            x::app::Document again(sandbox.path(name));
            if (!again.load() || (name == "f.json" && again.values() != document.values()))
                throw std::runtime_error("saved file read back differently"); // xstyle: ignore LU-EXCEPTION - test: a foreign exception on purpose
        });
    }
}

// Random changes of a TOML document: the file always reads back as the values
TEST(Document, FuzzTomlEdit)
{
    x::testkit::Sandbox sandbox;
    std::mt19937_64 random(7);
    const std::vector<std::string> keys = {"name", "ratio", "list", "net", "net.port", "net.a key", "net.inline", "net.inline.x",
        "net.tls", "net.tls.enabled", "peer", "new", "net.new", "other.deep.key"};
    const std::vector<x::app::Value> samples = {1, "text\n\"quoted\"", true, 2.5, x::app::Value::array({1, 2}), x::app::Value::object(), {{"k", "v"}}, nullptr};

    for (int round = 0; round < 800; ++round) {
        x::app::Document document = load(sandbox, "r.toml", TOML);
        for (std::size_t i = 0, changes = 1 + random() % 4; i < changes; ++i) {
            const std::string& key = keys[random() % keys.size()];
            if (random() % 4 == 0) (void)document.erase(key);
            else x::app::make_key(document.values(), key) = samples[random() % samples.size()];
        }
        document.save();

        x::app::Document again(document.file());
        ASSERT_TRUE(again.load()) << "round " << round;
        x::app::Value expected = document.values();
        x::app::Value read = again.values();
        // TOML has no null: compared without them
        const std::function<void(x::app::Value&)> strip = [&strip](x::app::Value& value) {
            if (value.is_object()) {
                for (auto it = value.begin(); it != value.end();) {
                    if (it->is_null()) it = value.erase(it);
                    else {strip(*it); ++it;}
                }
            }
        };
        strip(expected);
        ASSERT_EQ(read, expected) << "round " << round << "\n" << *x::app::read_file(document.file());
    }
}

/* ------------------------------- parse_toml ------------------------------- */

TEST(parse_toml, TextWithoutFile)
{
    const x::app::Value value = x::app::parse_toml(TOML);

    EXPECT_EQ(value["net"]["port"], 4000);
    EXPECT_EQ(value["peer"][0]["host"], "a");
    EXPECT_TRUE(x::app::parse_toml("").empty());
}

TEST(parse_toml, NameInTheError)
{
    try {
        (void)x::app::parse_toml("a = 1\nb = \n", "manifest.toml");
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::Parser);
        EXPECT_NE(std::string(e.formated()).find("manifest.toml"), std::string::npos);
    }
    EXPECT_THROW((void)x::app::parse_toml("a = " + std::string(100000, '[')), utils::exception::IException); // no stack overflow
}
