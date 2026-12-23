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
##  @file Service.cpp

File Description:
##  Unit tests of Service
\**************************************************************/

#define _Exception
#include <utils/utils.hpp>
#include "x/app/service/Autostart.hpp"
#include "x/app/service/Service.hpp"
#include "x/app/paths/files.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>

static x::app::Unit demo(void)
{
    x::app::Unit unit;

    unit.description = "Demo service";
    unit.command = {"/opt/my app/demo", "service", "run", "100%", "$HOME", "a\"b"};
    unit.environment = {{"DEMO_HOME", "/tmp/a b"}, {"RATE", "5%"}};
    unit.after = {"graphical-session.target"};
    unit.partOf = "graphical-session.target";
    unit.nice = 10;
    return unit;
}

/* ------------------------------- text ------------------------------- */

TEST(text, Unit)
{
    EXPECT_EQ(x::app::unit_text(demo()),
        "[Unit]\nDescription=Demo service\nAfter=graphical-session.target\nPartOf=graphical-session.target\n"
        "\n[Service]\nExecStart=\"/opt/my app/demo\" service run 100%% $$HOME \"a\\\"b\"\n"
        "Environment=\"DEMO_HOME=/tmp/a b\"\nEnvironment=RATE=5%%\n"
        "Restart=on-failure\nRestartSec=10\nNice=10\n"
        "\n[Install]\nWantedBy=graphical-session.target\n");
}

TEST(text, DesktopEntry)
{
    const std::string entry = x::app::desktop_entry("demo", {"/opt/my app/demo", "--gui", "50%", "a\\b"}, "Demo");

    EXPECT_NE(entry.find("Exec=\"/opt/my app/demo\" --gui 50%% \"a\\\\\\\\b\"\n"), std::string::npos);
    EXPECT_NE(entry.find("Type=Application\nName=demo\n"), std::string::npos);
}

TEST(text, NoInjectedLine)
{
    x::app::Unit unit = demo();

    unit.command.push_back("x\nExecStartPre=/bin/evil");
    EXPECT_THROW((void)x::app::unit_text(unit), utils::exception::IException);
    EXPECT_THROW((void)x::app::desktop_entry("demo", {"a\nExec=evil"}, ""), utils::exception::IException);
    for (const std::string name: {"", "../x", "a/b", ".x"})
        EXPECT_THROW(x::app::check_name(name), utils::exception::IException) << name;
}

#ifndef _WIN32

    /* ------------------------------- Service ------------------------------- */

    // systemctl replaced by true / false: the one of the user is never touched
    TEST(Service, InstallAndRemove)
    {
        x::testkit::Sandbox sandbox;
        const x::app::Service service("demo", "true");

        EXPECT_FALSE(service.installed());
        EXPECT_EQ(service.file(), sandbox.path("home/.config/systemd/user/demo.service"));
        service.install(demo());
        EXPECT_TRUE(service.installed());
        EXPECT_EQ(x::app::read_file(service.file()), x::app::unit_text(demo()));
        EXPECT_TRUE(service.control("start"));
        EXPECT_TRUE(service.active());
        service.remove();
        EXPECT_FALSE(service.installed());
        service.remove();
    }

    TEST(Service, RefusedAndUnknown)
    {
        EXPECT_FALSE(x::app::Service("demo", "false").control("start"));
        EXPECT_FALSE(x::app::Service("demo", "no-such-program-of-libx").active());
        EXPECT_THROW((void)x::app::Service("demo", "true").control("poweroff"), utils::exception::IException);
        EXPECT_THROW(x::app::Service("../demo"), utils::exception::IException);
    }

    /* ------------------------------- Autostart ------------------------------- */

    TEST(Autostart, EnableAndDisable)
    {
        x::testkit::Sandbox sandbox;
        const x::app::Autostart autostart("demo");

        EXPECT_FALSE(autostart.enabled());
        autostart.enable({"demo", "--gui"}, "Demo");
        EXPECT_TRUE(autostart.enabled());
        EXPECT_NE(x::app::read_file(sandbox.path("home/.config/autostart/demo.desktop"))->find("Exec=demo --gui\n"), std::string::npos);
        autostart.disable();
        EXPECT_FALSE(autostart.enabled());
        autostart.disable();
    }

#endif

TEST(LaunchAgent, Plist)
{
    const std::string text = x::app::launch_agent("demo", {"/Applications/Demo", "--name", "a<b&c"});

    EXPECT_NE(text.find("<key>Label</key>\n\t<string>demo</string>"), std::string::npos);
    EXPECT_NE(text.find("<string>/Applications/Demo</string>\n\t\t<string>--name</string>\n\t\t<string>a&lt;b&amp;c</string>"), std::string::npos);
    EXPECT_NE(text.find("<key>RunAtLoad</key>"), std::string::npos);
    EXPECT_THROW((void)x::app::launch_agent("demo", {}), utils::exception::IException);
    EXPECT_THROW((void)x::app::launch_agent("demo", {"a\nb"}), utils::exception::IException);
}
