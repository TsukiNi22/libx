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
##  @file Status.cpp

File Description:
##  Unit tests of the status
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/suite/status/Status.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include "x/app/paths/Paths.hpp"
#include <gtest/gtest.h>
#include <filesystem>

/* ------------------------------- Status ------------------------------- */

TEST(Status, OwnProcessRunning)
{
    x::suite::Manifest manifest;
    manifest.name = "self";
    manifest.process = x::app::executable_path().stem().string();

    EXPECT_TRUE(x::suite::read_status(manifest).running);
    manifest.process = "x-no-such-program";
    EXPECT_FALSE(x::suite::read_status(manifest).running);
}

TEST(Status, NothingAsked)
{
    x::suite::Manifest manifest;
    manifest.name = "empty";

    const x::suite::Status status = x::suite::read_status(manifest);
    EXPECT_EQ(status.name, "empty");
    EXPECT_FALSE(status.version.has_value());
    EXPECT_FALSE(status.running);
    EXPECT_EQ(status.service, x::suite::ServiceState::None);
}

TEST(Status, Reports)
{
    const std::vector<x::suite::Status> statuses = {
        {"xtty", "1.0.0", true, x::suite::ServiceState::Active},
        {"xdump", std::nullopt, false, x::suite::ServiceState::None},
    };
    const std::string text = x::suite::status_text(statuses);
    const x::app::Value json = x::suite::status_json(statuses);

    EXPECT_NE(text.find("xtty   1.0.0  running      service active\n"), std::string::npos) << text;
    EXPECT_NE(text.find("xdump  -      not running\n"), std::string::npos) << text;
    EXPECT_EQ(json["apps"][0]["service"], "active");
    EXPECT_TRUE(json["apps"][1]["version"].is_null());
}

// The fake programs are shell scripts
#if !defined(_WIN32)

    class StatusPrograms: public ::testing::Test {
        protected:
            x::testkit::Sandbox _sandbox;
            x::suite::Manifest _manifest;

            void SetUp(void) override
            {
                this->_sandbox.set("PATH", this->_sandbox.path("bin").string() + ":/usr/bin:/bin");
                this->_manifest.name = "xfake";
            }

            std::string script(const std::string& name, const std::string& body)
            {
                const std::filesystem::path file = this->_sandbox.path("bin") / name;

                x::app::write_file(file, "#!/bin/sh\n" + body + "\n");
                std::filesystem::permissions(file, std::filesystem::perms::owner_all);
                return file.string();
            }
    };

    TEST_F(StatusPrograms, VersionOfTheProgram)
    {
        this->_manifest.program = "xfake";
        EXPECT_FALSE(x::suite::read_status(this->_manifest).version.has_value()); // not installed

        (void)this->script("xfake", "echo 'warning: library 9.9.9' >&2\necho \"xfake v1.2.3 ($1)\"");
        EXPECT_EQ(x::suite::read_status(this->_manifest).version, "1.2.3");
    }

    TEST_F(StatusPrograms, FailingOrHangingProgram)
    {
        this->_manifest.program = "xfake";
        (void)this->script("xfake", "echo 'xfake 1.0.0'\nexit 1");
        EXPECT_FALSE(x::suite::read_status(this->_manifest).version.has_value());

        (void)this->script("xfake", "exec sleep 30");
        const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
        EXPECT_FALSE(x::suite::read_status(this->_manifest, {.timeout = std::chrono::milliseconds(200)}).version.has_value());
        EXPECT_LT(std::chrono::steady_clock::now() - start, std::chrono::seconds(10));
    }

    TEST_F(StatusPrograms, Service)
    {
        this->_manifest.service = "xfake-test-service";
        x::suite::StatusOptions options;

        options.systemctl = this->script("systemctl", "exit 3");
        EXPECT_EQ(x::suite::read_status(this->_manifest, options).service, x::suite::ServiceState::None);
        x::app::write_file(this->_sandbox.path("home") / ".config" / "systemd" / "user" / "xfake-test-service.service", "[Unit]\n");
        this->_sandbox.set("XDG_CONFIG_HOME", (this->_sandbox.path("home") / ".config").string());
        EXPECT_EQ(x::suite::read_status(this->_manifest, options).service, x::suite::ServiceState::Stopped);
        (void)this->script("systemctl", "exit 0");
        EXPECT_EQ(x::suite::read_status(this->_manifest, options).service, x::suite::ServiceState::Active);
        (void)this->script("systemctl", "[ \"$2\" = is-failed ] && exit 0\nexit 3");
        EXPECT_EQ(x::suite::read_status(this->_manifest, options).service, x::suite::ServiceState::Failed);
    }

#endif
