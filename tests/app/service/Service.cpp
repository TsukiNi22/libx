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

static x::app::Timer daily(void)
{
    x::app::Timer timer;

    timer.description = "Demo backup";
    timer.onCalendar = {"daily"};
    timer.command = {"/opt/my app/demo", "backup", "100%", "$HOME"};
    return timer;
}

/* ------------------------------- text ------------------------------- */

TEST(text, Timer)
{
    x::app::Timer timer = daily();

    EXPECT_EQ(x::app::timer_text(timer),
        "[Unit]\nDescription=Demo backup\n\n[Timer]\nOnCalendar=daily\nPersistent=true\n\n[Install]\nWantedBy=timers.target\n");
    EXPECT_EQ(x::app::timer_service_text(timer),
        "[Unit]\nDescription=Demo backup\n\n[Service]\nType=oneshot\nExecStart=\"/opt/my app/demo\" backup 100%% $$HOME\n");
    timer.persistent = false;
    timer.randomDelaySeconds = 60;
    EXPECT_NE(x::app::timer_text(timer).find("OnCalendar=daily\nRandomizedDelaySec=60\n"), std::string::npos);
    timer.onCalendar = {"daily\nUnit=evil.service"};
    EXPECT_THROW((void)x::app::timer_text(timer), utils::exception::IException);
    timer.onCalendar = {"daily", ""};
    EXPECT_THROW((void)x::app::timer_text(timer), utils::exception::IException);
    timer.onCalendar = {};
    EXPECT_THROW((void)x::app::timer_text(timer), utils::exception::IException);
    timer.command.push_back("x\nExecStartPre=/bin/evil");
    EXPECT_THROW((void)x::app::timer_service_text(timer), utils::exception::IException);
    timer.command.clear();
    EXPECT_THROW((void)x::app::timer_service_text(timer), utils::exception::IException);
}

TEST(text, TimerTriggers)
{
    x::app::Timer timer = daily();

    timer.onCalendar = {"Mon *-*-* 09:00:00", "Fri *-*-* 18:00:00"};
    timer.onStartup = "5min";
    timer.onActive = "6h";
    EXPECT_NE(x::app::timer_text(timer).find("[Timer]\nOnStartupSec=5min\nOnUnitActiveSec=6h\n"
        "OnCalendar=Mon *-*-* 09:00:00\nOnCalendar=Fri *-*-* 18:00:00\nPersistent=true\n\n[Install]"), std::string::npos);
    timer.onCalendar = {};
    EXPECT_NE(x::app::timer_text(timer).find("[Timer]\nOnStartupSec=5min\nOnUnitActiveSec=6h\n\n[Install]"), std::string::npos);
    timer.onStartup = "";
    EXPECT_NE(x::app::timer_text(timer).find("[Timer]\nOnActiveSec=6h\nOnUnitActiveSec=6h\n\n[Install]"), std::string::npos);
    timer.onActive = "6h\nUnit=evil.service";
    EXPECT_THROW((void)x::app::timer_text(timer), utils::exception::IException);
}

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

    TEST(Service, Failed)
    {
        EXPECT_TRUE(x::app::Service("demo", "true").failed());
        EXPECT_FALSE(x::app::Service("demo", "false").failed());
    }

    TEST(Service, Timer)
    {
        x::testkit::Sandbox sandbox;
        const x::app::Service service("demo", "true");

        EXPECT_FALSE(service.timerInstalled());
        EXPECT_EQ(service.timerFile(), sandbox.path("home/.config/systemd/user/demo.timer"));
        EXPECT_TRUE(service.installTimer(daily()));
        EXPECT_TRUE(service.timerInstalled());
        EXPECT_FALSE(service.installed()); // the .service of the timer is not the unit of install()
        EXPECT_EQ(x::app::read_file(service.timerFile()), x::app::timer_text(daily()));
        service.removeTimer();
        EXPECT_FALSE(service.timerInstalled());
        service.removeTimer();
    }

    TEST(Service, InstallReplacesTheTimer)
    {
        x::testkit::Sandbox sandbox;
        const x::app::Service service("demo", "true");

        EXPECT_TRUE(service.installTimer(daily()));
        service.install(demo());
        EXPECT_TRUE(service.installed());
        EXPECT_FALSE(service.timerInstalled());
    }

    TEST(Service, TimerRefused)
    {
        x::testkit::Sandbox sandbox;

        EXPECT_FALSE(x::app::Service("demo", "false").installTimer(daily()));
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
