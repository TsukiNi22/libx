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
##  @file keyboard.cpp

File Description:
##  Unit tests of the shortcuts and of their help
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/ui/UiDriver.hpp"
#include "x/ui/widgets/keyboard.hpp"
#include <gtest/gtest.h>
#include <QTreeWidget>
#include <QDialog>

TEST(Keyboard, KeySequences)
{
    (void)x::testkit::test_application();

    EXPECT_EQ(x::ui::key_sequences("Ctrl+Q; F10").size(), 2);
    EXPECT_EQ(x::ui::key_sequences("Ctrl++").size(), 1);
    EXPECT_TRUE(x::ui::key_sequences("").isEmpty());
}

TEST(Keyboard, ShortcutOfTheDesign)
{
    (void)x::testkit::test_application();
    QWidget window;
    int quit = 0;

    x::ui::add_shortcut(&window, "quit", [&quit](void) {++quit;});
    x::testkit::UiDriver driver(window);
    driver.press("Ctrl+Q");
    EXPECT_TRUE(driver.wait([&quit](void) {return quit == 1;}));
}

TEST(Keyboard, UnknownShortcut)
{
    (void)x::testkit::test_application();
    QWidget window;

    try {
        x::ui::add_shortcut(&window, "no-such-shortcut", [](void) {});
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), utils::exception::InternalCode::UnknownKey);
    }
}

TEST(Keyboard, HelpDialogClosesWithItsButton)
{
    (void)x::testkit::test_application();
    const x::design::Texts texts;
    const std::unique_ptr<QDialog> dialog{x::ui::make_shortcuts_dialog(texts, {x::design::shortcuts.begin(), x::design::shortcuts.end()})};

    x::testkit::UiDriver driver(*dialog);
    const QTreeWidget* list = dialog->findChild<QTreeWidget*>();
    ASSERT_NE(list, nullptr);
    EXPECT_EQ(list->findItems("Ctrl+Q", Qt::MatchExactly, 1).size(), 1);
    EXPECT_TRUE(driver.unnamed().empty());
    driver.click("close");
    EXPECT_FALSE(dialog->isVisible());
}
