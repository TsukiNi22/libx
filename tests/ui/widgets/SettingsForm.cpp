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
##  @file SettingsForm.cpp

File Description:
##  Unit tests of the SettingsForm
\**************************************************************/

#include "x/ui/widgets/SettingsForm.hpp"
#include "x/testkit/ui/UiDriver.hpp"
#include <gtest/gtest.h>
#include <QVBoxLayout>

TEST(SettingsForm, FieldsTellTheirChanges)
{
    (void)x::testkit::test_application();
    std::optional<bool> checked;
    std::optional<int> number;
    QString choice;
    x::ui::SettingsForm form;

    form.section("General");
    form.addCheck("Notify", false, [&checked](const bool value) {checked = value;})->setObjectName("notify");
    form.addChoice("Mode", {{"a", "First"}, {"b", "Second"}}, "a", [&choice](const QString& id) {choice = id;})->setObjectName("mode");
    form.addNumber("Port", 80, 1, 100, [&number](const int value) {number = value;})->setObjectName("port");
    form.note("A note");

    x::testkit::UiDriver driver(form);
    driver.click("notify");
    EXPECT_EQ(checked, true);
    EXPECT_EQ(driver.value("notify"), "true");

    driver.choose("mode", "Second");
    EXPECT_EQ(choice, "b");

    driver.get("port").setFocus();
    driver.press("Up");
    EXPECT_EQ(number, 81);
}

TEST(SettingsForm, TextIsToldOnceAndOnlyWhenChanged)
{
    (void)x::testkit::test_application();
    QStringList told;
    x::ui::SettingsForm form;

    form.addText("Name", "old", [&told](const QString& value) {told << value;})->setObjectName("name");

    x::testkit::UiDriver driver(form);
    driver.get("name").setFocus();
    driver.press("Return");
    EXPECT_TRUE(told.isEmpty());

    driver.press("End");
    driver.type("name", "er");
    driver.press("Return");
    driver.press("Return");
    EXPECT_EQ(told, QStringList{"older"});
}

TEST(SettingsForm, EveryFieldIsNamedAndReachedByTab)
{
    (void)x::testkit::test_application();
    x::ui::SettingsForm form;

    form.addCheck("Notify", true, {});
    form.addText("Name", "x", {});
    form.addNumber("Port", 1, 1, 2, {});

    x::testkit::UiDriver driver(form);
    EXPECT_TRUE(driver.unnamed().empty());
    EXPECT_GE(driver.tabOrder().size(), 3u);
}
