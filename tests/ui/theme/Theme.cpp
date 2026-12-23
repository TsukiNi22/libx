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
##  @file Theme.cpp

File Description:
##  Unit tests of the Theme, the style sheet and the icons
\**************************************************************/

#include "x/testkit/ui/UiDriver.hpp"
#include "x/ui/theme/Theme.hpp"
#include "x/ui/theme/icons.hpp"
#include <gtest/gtest.h>
#include <QPalette>
#include <memory>

TEST(Theme, TokensAreReplaced)
{
    (void)x::testkit::test_application();

    const x::design::Scheme dark = x::design::Scheme::Dark;
    const QString accent = x::ui::color(dark, x::design::Color::Accent).name();

    EXPECT_EQ(x::ui::expand_style("a: @accent;", dark), "a: " + accent + ";");
    EXPECT_TRUE(x::ui::expand_style("r: @radius;", dark).endsWith("px;"));
    EXPECT_EQ(x::ui::expand_style("@nope @ @", dark), "@nope @ @");
    EXPECT_EQ(x::ui::expand_style("", dark), "");
}

TEST(Theme, NoTokenIsLeft)
{
    (void)x::testkit::test_application();
    for (const x::design::Scheme scheme: {x::design::Scheme::Light, x::design::Scheme::Dark}) {
        const QString sheet = x::ui::style_sheet(scheme);
        const qsizetype left = sheet.indexOf(u'@');

        EXPECT_FALSE(sheet.isEmpty());
        EXPECT_EQ(left, -1) << sheet.sliced(std::max<qsizetype>(left, 0), std::min<qsizetype>(sheet.size() - std::max<qsizetype>(left, 0), 40)).toStdString();
    }
}

TEST(Theme, ModeIsAppliedAndTold)
{
    QApplication& app = x::testkit::test_application();
    std::unique_ptr<QObject> context = std::make_unique<QObject>();
    int told = 0;

    x::ui::Theme::apply(app, x::design::Mode::Dark);
    x::ui::Theme::onChange(context.get(), [&told](void) {++told;});
    EXPECT_EQ(x::ui::Theme::scheme(), x::design::Scheme::Dark);
    EXPECT_EQ(app.palette().color(QPalette::Window), x::ui::Theme::color(x::design::Color::Bg));

    x::ui::Theme::setMode(x::design::Mode::Light);
    EXPECT_EQ(x::ui::Theme::mode(), x::design::Mode::Light);
    EXPECT_EQ(x::ui::Theme::scheme(), x::design::Scheme::Light);
    EXPECT_EQ(told, 1);

    // Dropped with its context
    context.reset();
    x::ui::Theme::setMode(x::design::Mode::Auto);
    EXPECT_EQ(told, 1);
}

TEST(Theme, ExtraSheetUsesTheTokens)
{
    QApplication& app = x::testkit::test_application();

    x::ui::Theme::apply(app, x::design::Mode::Dark, "#app { color: @accent; }");
    EXPECT_TRUE(app.styleSheet().contains("#app { color: " + x::ui::Theme::color(x::design::Color::Accent).name()));
    x::ui::Theme::apply(app, x::design::Mode::Auto);
}

TEST(Theme, Icons)
{
    (void)x::testkit::test_application();

    EXPECT_EQ(x::ui::icon_pixmap(x::ui::Icon::Check, Qt::red, 16, 2.0).width(), 32);
    EXPECT_FALSE(x::ui::make_icon(x::ui::Icon::Close).isNull());
    EXPECT_EQ(x::ui::dot_pixmap(Qt::green, 12).width(), 12);
    EXPECT_FALSE(x::ui::monospace_family().isEmpty());
}
