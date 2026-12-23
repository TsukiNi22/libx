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
##  @file Manifest.cpp

File Description:
##  Unit tests of the manifest
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/suite/manifest/Manifest.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include "x/testkit/fuzz.hpp"
#include <gtest/gtest.h>

static const std::string FULL = R"(
name = "xtty"
summary = "SSH client and durable terminal sessions"
repo = "https://github.com/TsukiNi22/xtty"
docs = "https://tsukini22.github.io/xtty/docs/"
changelog = "CHANGELOG.md"
extra = "ignored"

[packages]
linux = { universe = "xtty" }
windows = { asset = "xtty-windows-x64-setup.exe" }
android = { asset = "xtty.apk" }

[status]
version = "xtty --version"
service = "xtty.service"
process = "xtty"
)";

static x::suite::Manifest load(x::testkit::Sandbox& sandbox, const std::string& text)
{
    x::app::write_file(sandbox.path("xsuite.toml"), text);
    return x::suite::load_manifest(sandbox.path("xsuite.toml"));
}

/* ------------------------------- Manifest ------------------------------- */

TEST(Manifest, Full)
{
    x::testkit::Sandbox sandbox;
    const x::suite::Manifest manifest = load(sandbox, FULL);

    EXPECT_EQ(manifest.name, "xtty");
    EXPECT_EQ(manifest.repo, "https://github.com/TsukiNi22/xtty");
    EXPECT_EQ(manifest.changelog, "CHANGELOG.md");
    EXPECT_EQ(manifest.universe, "xtty");
    EXPECT_EQ(manifest.windowsAsset, "xtty-windows-x64-setup.exe");
    EXPECT_EQ(manifest.androidAsset, "xtty.apk");
    EXPECT_EQ(manifest.program, "xtty");
    EXPECT_EQ(manifest.service, "xtty");
    EXPECT_EQ(manifest.process, "xtty");
}

TEST(Manifest, OnlyTheRequiredKeys)
{
    x::testkit::Sandbox sandbox;
    const x::suite::Manifest manifest = load(sandbox, "name = \"a\"\nsummary = \"b\"\nrepo = \"https://example.org/a\"\n");

    EXPECT_EQ(manifest.name, "a");
    EXPECT_TRUE(manifest.program.empty());
    EXPECT_TRUE(manifest.service.empty());
    EXPECT_TRUE(manifest.universe.empty());
}

TEST(Manifest, EveryProblemListed)
{
    EXPECT_EQ(x::suite::check_manifest(x::app::Value::object()).size(), 3u);
    EXPECT_EQ(x::suite::check_manifest({{"name", 1}, {"summary", "two\nlines"}, {"repo", "http://example.org"}}).size(), 3u);
}

TEST(Manifest, RefusesAFreeCommand)
{
    const x::app::Value base = {{"name", "a"}, {"summary", "b"}, {"repo", "https://example.org/a"}};
    const std::vector<std::string> commands = {
        "rm -rf / --version", "/bin/a --version", "a --version; rm x", "rm --version", "a -c", "a  --version", "--version", "../a --version",
    };

    for (const std::string& command: commands) {
        x::app::Value values = base;
        values["status"]["version"] = command;
        EXPECT_FALSE(x::suite::check_manifest(values).empty()) << command;
    }
}

TEST(Manifest, RefusesPaths)
{
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"name", "a/b"}, {"name", "Upper"}, {"changelog", "../secret"}, {"changelog", "/etc/passwd"},
        {"packages.windows.asset", "..\\setup.exe"}, {"packages.windows.asset", "C:setup.exe"},
        {"packages.linux.universe", "-y"}, {"status.service", "a"}, {"status.service", "../a.service"}, {"status.process", "a b"},
    };

    for (const auto &[key, value]: cases) {
        x::app::Value values = {{"name", "a"}, {"summary", "b"}, {"repo", "https://example.org/a"}};
        x::app::make_key(values, key) = value;
        EXPECT_EQ(x::suite::check_manifest(values).size(), 1u) << key << " = " << value;
    }
}

TEST(Manifest, Errors)
{
    x::testkit::Sandbox sandbox;

    try {
        (void)x::suite::load_manifest(sandbox.path("absent.toml"));
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::Read);
    }
    for (const std::string& text: {std::string("name = "), std::string("name = \"a\"")}) {
        try {
            (void)load(sandbox, text);
            FAIL() << "Expected an exception";
        } catch (const utils::exception::IException& e) {
            EXPECT_EQ(e.getCode(), utils::exception::InternalCode::Parser);
        }
    }
}

TEST(Manifest, Fuzzed)
{
    x::testkit::Sandbox sandbox;

    x::testkit::fuzz({FULL}, 500, [&sandbox](const std::string& input) {
        try {
            (void)load(sandbox, input);
        } catch (const utils::exception::IException&) { /* refused */ }
    });
}
