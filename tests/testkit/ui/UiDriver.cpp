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
##  @file UiDriver.cpp

File Description:
##  Unit tests of the UiDriver on a small window
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/ui/UiDriver.hpp"
#include "x/testkit/Sandbox.hpp"
#include <gtest/gtest.h>
#include <QPushButton>
#include <QVBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <fstream>
#include <QLabel>

// A button that shows what it did, a field, a box, a list and a disabled button
class Form: public QWidget {
    public:
        QLabel* shown = new QLabel("waiting");
        QLineEdit* name = new QLineEdit();

        Form()
        {
            QVBoxLayout* layout = new QVBoxLayout(this);
            QPushButton* greet = new QPushButton("&Greet");
            QPushButton* off = new QPushButton("Off");
            QCheckBox* loud = new QCheckBox("Loud");
            QComboBox* color = new QComboBox();

            greet->setObjectName("greet");
            off->setObjectName("off");
            off->setEnabled(false);
            loud->setObjectName("loud");
            color->setObjectName("color");
            color->setAccessibleName("Color");
            color->addItems({"Red", "Blue"});
            this->name->setObjectName("name");
            this->name->setAccessibleName("Name");
            this->shown->setObjectName("shown");
            (void)QObject::connect(greet, &QPushButton::clicked, this, [this](void) {this->shown->setText("Hello " + this->name->text());});
            for (QWidget* widget: std::initializer_list<QWidget*>{this->name, greet, off, loud, color, this->shown})
                layout->addWidget(widget);
        };
};

static void expect_code(const std::function<void(void)>& run, const utils::exception::InternalCode code)
{
    try {
        run();
        FAIL() << "Expected an exception";
    } catch (const utils::exception::IException& e) {
        EXPECT_EQ(e.getCode(), code);
    }
}

TEST(UiDriver, TypeAndClick)
{
    (void)x::testkit::test_application();
    Form form;
    x::testkit::UiDriver driver(form);

    driver.type("name", "Ada é ☂");
    driver.click("Greet"); // by its text, without the mnemonic
    EXPECT_EQ(driver.value("shown"), "Hello Ada é ☂");
}

TEST(UiDriver, FindByNameAccessibleNameAndText)
{
    (void)x::testkit::test_application();
    Form form;
    x::testkit::UiDriver driver(form);

    EXPECT_EQ(driver.find("greet"), driver.find("Greet"));
    EXPECT_EQ(driver.find("Name"), form.name);
    EXPECT_EQ(driver.find("nothing"), nullptr);
}

TEST(UiDriver, Errors)
{
    (void)x::testkit::test_application();
    Form form;
    x::testkit::UiDriver driver(form);

    expect_code([&driver](void) {driver.click("nothing");}, utils::exception::InternalCode::UnknownKey);
    expect_code([&driver](void) {driver.click("off");}, utils::exception::InternalCode::InvalidAction);
    expect_code([&driver](void) {driver.choose("color", "Green");}, utils::exception::InternalCode::UnknownKey);
    expect_code([&driver](void) {driver.choose("greet", "Red");}, utils::exception::InternalCode::InvalidAction);
    expect_code([&driver](void) {driver.press("NoSuchKey");}, utils::exception::InternalCode::InvalidArgument);
    form.name->hide();
    expect_code([&driver](void) {driver.type("name", "x");}, utils::exception::InternalCode::InvalidAction);
}

TEST(UiDriver, DestroyedWindow)
{
    (void)x::testkit::test_application();
    std::unique_ptr<Form> form = std::make_unique<Form>();
    const x::testkit::UiDriver driver(*form);

    form.reset();
    expect_code([&driver](void) {(void)driver.find("greet");}, utils::exception::InternalCode::InvalidAction);
}

TEST(UiDriver, Script)
{
    (void)x::testkit::test_application();
    Form form;
    x::testkit::UiDriver driver(form);

    (void)driver.run({{"do", "click"}, {"target", "loud"}});
    EXPECT_EQ(driver.run({{"do", "value"}, {"target", "loud"}}), "true");
    (void)driver.run({{"do", "choose"}, {"target", "color"}, {"item", "Blue"}});
    EXPECT_EQ(driver.run({{"do", "value"}, {"target", "color"}}), "Blue");
    EXPECT_EQ(driver.run({{"do", "wait"}, {"text", "waiting"}}), true);
    for (const x::app::Value& wrong: {x::app::Value{{"do", "fly"}}, x::app::Value{{"do", "click"}}, x::app::Value("click")})
        expect_code([&driver, &wrong](void) {(void)driver.run(wrong);}, utils::exception::InternalCode::InvalidArgument);
}

TEST(UiDriver, TreeTabOrderAndUnnamed)
{
    (void)x::testkit::test_application();
    Form form;
    x::testkit::UiDriver driver(form);

    const x::app::Value tree = driver.tree();
    ASSERT_EQ(tree.at("children").size(), 6u);
    EXPECT_EQ(tree.at("children").at(1).at("text"), "Greet");
    EXPECT_EQ(tree.at("children").at(2).at("enabled"), false);

    EXPECT_EQ(driver.tabOrder(), (std::vector<std::string>{"name", "greet", "loud", "color"}));
    EXPECT_TRUE(driver.unnamed().empty());
    form.name->setAccessibleName("");
    EXPECT_EQ(driver.unnamed(), std::vector<std::string>{"QLineEdit"});
}

TEST(UiDriver, WaitGivesUp)
{
    (void)x::testkit::test_application();
    Form form;
    const x::testkit::UiDriver driver(form);

    EXPECT_FALSE(driver.waitText("never", std::chrono::milliseconds{30}));
}

TEST(UiDriver, Screenshot)
{
    (void)x::testkit::test_application();
    x::testkit::Sandbox sandbox;
    Form form;
    const x::testkit::UiDriver driver(form);

    driver.screenshot(sandbox.path("shot.png"));
    EXPECT_GT(std::filesystem::file_size(sandbox.path("shot.png")), 0u);
    expect_code([&driver, &sandbox](void) {driver.screenshot(sandbox.path("no/such/folder.png"));}, utils::exception::InternalCode::Write);
}
