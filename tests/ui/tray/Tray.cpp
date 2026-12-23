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
##  @file Tray.cpp

File Description:
##  Unit tests of the Tray menu and of the probes of the interface, without a system tray
\**************************************************************/

#include "x/testkit/ui/UiDriver.hpp"
#include "x/ui/theme/icons.hpp"
#include "x/ui/tray/Tray.hpp"
#include "x/ui/doctor.hpp"
#include <gtest/gtest.h>
#include <algorithm>

TEST(Tray, ActionsWorkWithoutATray)
{
    (void)x::testkit::test_application();
    const x::design::Texts texts;
    QWidget window;
    int ran = 0;
    std::optional<bool> checked;
    x::ui::Tray tray(x::ui::make_icon(x::ui::Icon::Devices), &window, texts, [](void) {});

    tray.add("Run", [&ran](void) {++ran;})->trigger();
    tray.separate();
    tray.addCheck("Check", false, [&checked](const bool value) {checked = value;})->trigger();
    EXPECT_EQ(ran, 1);
    EXPECT_EQ(checked, true);

    // Nothing to show on this platform: every method still works
    tray.setStatus(Qt::green);
    tray.setStatus(QColor());
    tray.setTooltip("tip");
    tray.notify("title", "text");
}

TEST(Tray, Probes)
{
    (void)x::testkit::test_application();
    x::app::Doctor doctor;

    x::ui::add_checks(doctor);

    const std::vector<x::app::Finding> findings = doctor.run();
    EXPECT_EQ(findings.size(), 2u);
    EXPECT_TRUE(x::app::healthy(findings));
}
