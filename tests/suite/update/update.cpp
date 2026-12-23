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
##  @file update.cpp

File Description:
##  Unit tests of the update check
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/suite/FakeFeed.hpp"
#include "x/suite/update/update.hpp"
#include "x/suite/update/key.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>

#ifndef TESTS_SUITE_KEY
    #error "TESTS_SUITE_KEY: path of ci/update-ed25519.pub.pem"
#endif
#include <filesystem>
#include <functional>

static void expect_code(const utils::exception::InternalCode code, const std::function<void(void)>& call)
{
    try {
        (void)call();
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), code) << e.formated();
    }
}

class UpdateTest: public ::testing::Test {
    protected:
        x::testkit::Sandbox _sandbox;
        x::testkit::FakeFeed _releases;

        x::suite::Feed fetch(void) {return x::suite::fetch_feed(this->_releases.source(), this->_releases.fetch());};

        x::app::Value feed(const std::string& version, const std::uint64_t sequence = 1) {return {{"format", 1}, {"generated", 1U}, {"expires", 4000000000U}, {"sequence", sequence}, {"apps", {{{"name", "xmouse"}, {"version", version}}}}};};
};

/* ------------------------------- Update ------------------------------- */

TEST_F(UpdateTest, SignedFeed)
{
    this->_releases.publish(this->feed("1.2.0"));

    EXPECT_EQ(this->fetch().apps.at(0).version, "1.2.0");
    EXPECT_EQ(this->_releases.requests().size(), 2U);
}

TEST_F(UpdateTest, AlteredFeed)
{
    this->_releases.publish(this->feed("1.2.0"));
    this->_releases.serve(this->_releases.source().url, this->feed("9.0.0").dump());

    expect_code(utils::exception::InternalCode::Encryption, [this](void) {(void)this->fetch();});
}

TEST_F(UpdateTest, KeyOfSomeoneElse)
{
    const x::testkit::FakeFeed other;
    x::suite::FeedSource source = this->_releases.source();

    this->_releases.publish(this->feed("1.2.0"));
    source.publicKey = other.publicKey();
    expect_code(utils::exception::InternalCode::Encryption, [this, &source](void) {(void)x::suite::fetch_feed(source, this->_releases.fetch());});
}

TEST_F(UpdateTest, MissingFeedOrSignature)
{
    expect_code(utils::exception::InternalCode::Read, [this](void) {(void)this->fetch();});
    this->_releases.serve(this->_releases.source().url, this->feed("1.2.0").dump());
    expect_code(utils::exception::InternalCode::Read, [this](void) {(void)this->fetch();});
}

TEST_F(UpdateTest, SignedButInvalid)
{
    this->_releases.publish({{"format", 7}});

    expect_code(utils::exception::InternalCode::Parser, [this](void) {(void)this->fetch();});
}

TEST_F(UpdateTest, ExpiredFeed)
{
    x::app::Value feed = this->feed("1.2.0");

    feed["expires"] = 2U;
    this->_releases.publish(feed);
    expect_code(utils::exception::InternalCode::Encryption, [this](void) {(void)this->fetch();});
}

TEST_F(UpdateTest, OlderFeedReplayed)
{
    x::suite::FeedSource source = this->_releases.source();

    source.state = this->_sandbox.path("sequence");
    const std::function<std::string(void)> read = [this, &source](void) {return x::suite::fetch_feed(source, this->_releases.fetch()).apps.at(0).version;};

    this->_releases.publish(this->feed("1.2.0", 7));
    EXPECT_EQ(read(), "1.2.0");
    EXPECT_EQ(read(), "1.2.0"); // the same one again
    this->_releases.publish(this->feed("1.3.0", 8));
    EXPECT_EQ(read(), "1.3.0");
    this->_releases.publish(this->feed("1.2.0", 7));
    expect_code(utils::exception::InternalCode::Encryption, [&read](void) {(void)read();});
    EXPECT_EQ(x::app::read_file(source.state), "8");
}

TEST_F(UpdateTest, DownloadAsset)
{
    x::app::Value feed = this->feed("1.2.0");
    feed["apps"][0]["assets"] = x::app::Value::array({this->_releases.publishAsset("xmouse.apk", "the application")});
    this->_releases.publish(feed);

    const x::suite::Asset asset = this->fetch().apps.at(0).assets.at(0);
    const std::filesystem::path file = this->_sandbox.path("xmouse.apk");

    x::suite::download_asset(asset, file, this->_releases.download());
    EXPECT_EQ(x::app::read_file(file), "the application");
}

TEST_F(UpdateTest, AlteredAssetIsNotWritten)
{
    x::app::Value feed = this->feed("1.2.0");
    feed["apps"][0]["assets"] = x::app::Value::array({this->_releases.publishAsset("xmouse.apk", "the application")});
    this->_releases.publish(feed);

    const x::suite::Asset asset = this->fetch().apps.at(0).assets.at(0);
    const std::filesystem::path file = this->_sandbox.path("xmouse.apk");

    this->_releases.serve(asset.url, "the applicatioN"); // same size
    expect_code(utils::exception::InternalCode::Encryption, [&](void) {x::suite::download_asset(asset, file, this->_releases.download());});
    this->_releases.serve(asset.url, "short");
    expect_code(utils::exception::InternalCode::Encryption, [&](void) {x::suite::download_asset(asset, file, this->_releases.download());});
    this->_releases.serve(asset.url, "much longer than the published one");
    expect_code(utils::exception::InternalCode::Read, [&](void) {x::suite::download_asset(asset, file, this->_releases.download());});
    EXPECT_FALSE(std::filesystem::exists(file));
    // No partial file is left
    for (const std::filesystem::directory_entry& entry: std::filesystem::directory_iterator(file.parent_path()))
        EXPECT_EQ(entry.path().string().find(".part-"), std::string::npos) << entry.path();
}

TEST(SuiteFeed, KeyOfTheReleaseWorkflow)
{
    EXPECT_EQ(x::app::read_file(TESTS_SUITE_KEY), x::suite::UPDATE_PUBLIC_KEY);
}

TEST(SuiteFeed, LastReleaseOfTheRepository)
{
    const x::suite::FeedSource source = x::suite::suite_feed("xmouse", "/tmp/state");

    EXPECT_EQ(source.url, "https://github.com/TsukiNi22/xmouse/releases/latest/download/updates.json");
    EXPECT_EQ(source.publicKey, x::suite::UPDATE_PUBLIC_KEY);
    EXPECT_EQ(source.state, "/tmp/state");
}
