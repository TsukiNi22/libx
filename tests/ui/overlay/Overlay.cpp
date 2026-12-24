/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file Overlay.cpp

File Description:
##  Unit tests of the overlay of the agents, without display
\**************************************************************/

#include "x/testkit/ui/UiDriver.hpp"
#include "x/ui/overlay/Overlay.hpp"
#include <QGuiApplication>
#include <gtest/gtest.h>
#include <QPushButton>
#include <algorithm>
#include <QScreen>

// The offscreen platform: one screen at (0, 0), nothing of the user is covered
class OverlayTest: public testing::Test {
    protected:
        void SetUp(void) override
        {
            (void)x::testkit::test_application();
            if (QGuiApplication::platformName() != "offscreen") GTEST_SKIP() << "would draw on the screen of the user";
        }
};

static bool covers(const std::vector<QRect>& areas, const QPoint& point)
{
    return std::any_of(areas.begin(), areas.end(), [&point](const QRect& area) {return area.contains(point);});
}

static QWidget* pill_widget(void)
{
    for (QWidget* widget: QApplication::topLevelWidgets())
        if (widget->objectName() == "x-agent-pill") return widget;
    return nullptr;
}

TEST_F(OverlayTest, NothingWithoutCursors)
{
    x::ui::Overlay overlay;

    EXPECT_TRUE(overlay.areas().empty());
    overlay.set({});
    overlay.setPill(std::nullopt);
    EXPECT_TRUE(overlay.areas().empty());
    EXPECT_FALSE(overlay.hiddenFromCapture());
    EXPECT_FALSE(x::ui::hide_from_capture(nullptr));
}

TEST_F(OverlayTest, TheArrowAndItsLineAreCovered)
{
    x::ui::Overlay overlay;

    overlay.set({{"a", "Agent", QColor(Qt::green), QPoint(100, 100), "reads the page", 0, QRect()}});
    const std::vector<QRect> areas = overlay.areas();
    EXPECT_TRUE(covers(areas, {100, 100}));
    EXPECT_TRUE(covers(areas, {120, 125})); // the name and the line, below on the right
    EXPECT_FALSE(covers(areas, {50, 50}));

    overlay.set({});
    EXPECT_TRUE(overlay.areas().empty());
}

TEST_F(OverlayTest, AFrameCoversOnlyItsSides)
{
    x::ui::Overlay overlay;

    overlay.setStyle(x::ui::CursorStyle::Frame);
    overlay.set({{"a", "Agent", QColor(Qt::green), QPoint(100, 100), "types", 7, QRect(50, 50, 300, 200)}});
    const std::vector<QRect> areas = overlay.areas();
    EXPECT_TRUE(covers(areas, {50, 150}));
    EXPECT_TRUE(covers(areas, {349, 150}));
    EXPECT_TRUE(covers(areas, {200, 249}));
    EXPECT_TRUE(covers(areas, {55, 45})); // the line above the window
    EXPECT_FALSE(covers(areas, {250, 200}));
}

TEST_F(OverlayTest, TheListIsInACorner)
{
    x::ui::Overlay overlay;
    const int height = QGuiApplication::primaryScreen()->geometry().height();

    overlay.setStyle(x::ui::CursorStyle::List);
    overlay.set({{"a", "Agent", QColor(Qt::green), QPoint(100, 100), "waits", 0, QRect()}});
    EXPECT_TRUE(covers(overlay.areas(), {20, height - 20}));
}

TEST_F(OverlayTest, ACursorOutOfTheScreensIsNotDrawn)
{
    x::ui::Overlay overlay;

    overlay.set({{"a", "Agent", QColor(Qt::green), QPoint(-5000, -5000), "lost", 0, QRect()}});
    EXPECT_TRUE(overlay.areas().empty());
}

TEST_F(OverlayTest, ThePillAndItsButtons)
{
    x::ui::Overlay overlay;
    std::vector<x::ui::PillAction> pressed;

    overlay.onPill([&pressed](const x::ui::PillAction action) {pressed.push_back(action);});
    overlay.set({{"a", "Agent", QColor(Qt::green), QPoint(100, 100), "", 0, QRect()}});
    overlay.setPill(x::ui::Pill{1, true, 0});
    QWidget* pill = pill_widget();
    ASSERT_NE(pill, nullptr);
    EXPECT_TRUE(pill->isVisible());
    EXPECT_FALSE(covers(overlay.areas(), {100, 100})); // cursors hidden
    EXPECT_TRUE(covers(overlay.areas(), pill->geometry().center()));

    pill->findChild<QPushButton*>("stop")->click();
    pill->findChild<QPushButton*>("toggle")->click();
    QCoreApplication::processEvents();
    EXPECT_EQ(pressed, (std::vector<x::ui::PillAction>{x::ui::PillAction::Stop, x::ui::PillAction::ToggleCursors}));

    overlay.setPill(std::nullopt);
    EXPECT_FALSE(pill->isVisible());
    EXPECT_TRUE(covers(overlay.areas(), {100, 100}));
}
