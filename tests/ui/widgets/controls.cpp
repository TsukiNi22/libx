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
##  @file controls.cpp

File Description:
##  Unit tests of the segmented choice, the switches, the toast and the confirmation
\**************************************************************/

#include "x/testkit/ui/UiDriver.hpp"
#include "x/ui/widgets/controls.hpp"
#include "x/ui/widgets/keyboard.hpp"
#include "x/ui/widgets/basics.hpp"
#include "x/ui/theme/Theme.hpp"
#include <gtest/gtest.h>
#include <QTableWidget>
#include <QHeaderView>
#include <QHBoxLayout>
#include <functional>
#include <QTimer>
#include <QLabel>

// Acts on the dialog shown by `ask` once it is there
static bool answered(const std::function<bool(void)>& ask, const std::function<void(x::testkit::UiDriver&)>& act)
{
    QTimer::singleShot(50, [act](void) {
        QWidget* dialog = QApplication::activeModalWidget();
        if (dialog == nullptr) return;
        x::testkit::UiDriver driver(*dialog);
        act(driver);
    });
    return ask();
}

TEST(Segmented, ChooseByClickAndKeyboard)
{
    QApplication& app = x::testkit::test_application();
    QString chosen;
    QWidget window;
    QHBoxLayout* layout = new QHBoxLayout(&window);

    x::ui::install_keyboard(app);
    layout->addWidget(x::ui::make_segmented({{"a", "First"}, {"b", "Second"}}, "a", [&chosen](const QString& id) {chosen = id;}));

    x::testkit::UiDriver driver(window);
    EXPECT_EQ(driver.value("a"), "true");
    driver.click("b");
    EXPECT_EQ(chosen, "b");
    EXPECT_EQ(driver.value("a"), "false");

    driver.get("a").setFocus();
    driver.press("Right");
    EXPECT_TRUE(driver.get("b").hasFocus());
    driver.press("Home");
    EXPECT_TRUE(driver.get("a").hasFocus());
    driver.press("Return");
    EXPECT_TRUE(driver.wait([&chosen](void) {return chosen == "a";}));
}

TEST(ThemeSwitch, AppliesThenSaves)
{
    QApplication& app = x::testkit::test_application();
    const x::design::Texts texts;
    std::optional<x::design::Mode> saved;
    QWidget window;
    QHBoxLayout* layout = new QHBoxLayout(&window);

    x::ui::Theme::apply(app, x::design::Mode::Auto);
    layout->addWidget(x::ui::make_theme_switch(texts, [&saved](const x::design::Mode mode) {saved = mode;}));

    x::testkit::UiDriver driver(window);
    driver.click("dark");
    EXPECT_EQ(saved, x::design::Mode::Dark);
    EXPECT_EQ(x::ui::Theme::mode(), x::design::Mode::Dark);
    x::ui::Theme::setMode(x::design::Mode::Auto);
}

TEST(LanguageSwitch, TellsTheChoice)
{
    (void)x::testkit::test_application();
    const x::design::Texts texts;
    std::optional<x::design::Language> saved;
    QWidget window;
    QHBoxLayout* layout = new QHBoxLayout(&window);

    layout->addWidget(x::ui::make_language_switch(texts, [&saved](const x::design::Language language) {saved = language;}));

    x::testkit::UiDriver driver(window);
    driver.click("fr");
    EXPECT_EQ(saved, x::design::Language::Fr);
}

TEST(Toast, TheLastOneReplaces)
{
    (void)x::testkit::test_application();
    QWidget window;
    window.resize(400, 300);
    x::testkit::UiDriver driver(window);

    x::ui::show_toast(&window, "one");
    x::ui::show_toast(&window, "two", x::ui::Tone::Ok, 50);
    ASSERT_EQ(window.findChildren<QLabel*>("toast").size(), 1);
    EXPECT_EQ(driver.value("toast"), "two");
    EXPECT_TRUE(driver.wait([&window](void) {return window.findChild<QLabel*>("toast") == nullptr;}));
}

TEST(Confirm, YesAndNo)
{
    (void)x::testkit::test_application();
    const x::design::Texts texts;
    const std::function<bool(void)> ask = [&texts](void) {return x::ui::confirm(nullptr, texts, "Title", "Sure?");};

    EXPECT_TRUE(answered(ask, [](x::testkit::UiDriver& dialog) {dialog.click("yes");}));
    EXPECT_FALSE(answered(ask, [](x::testkit::UiDriver& dialog) {dialog.click("no");}));
    EXPECT_FALSE(answered(ask, [](x::testkit::UiDriver& dialog) {dialog.press("Escape");}));
}

TEST(Confirm, DangerIsCancelledByReturn)
{
    (void)x::testkit::test_application();
    const x::design::Texts texts;

    EXPECT_FALSE(answered([&texts](void) {return x::ui::confirm(nullptr, texts, "Delete", "Sure?", true);},
        [](x::testkit::UiDriver& dialog) {dialog.press("Return");}));
}

TEST(View, RowsOfATableAreTall)
{
    (void)x::testkit::test_application();
    QTableWidget table(2, 1);

    x::ui::decorate_view(&table);
    EXPECT_EQ(table.verticalHeader()->defaultSectionSize(), 40);
    EXPECT_EQ(table.verticalHeader()->minimumSectionSize(), 40);
}
