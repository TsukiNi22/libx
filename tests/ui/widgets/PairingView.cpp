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
##  @file PairingView.cpp

File Description:
##  Unit tests of the PairingView and of the pairing request
\**************************************************************/

#include "x/ui/widgets/PairingView.hpp"
#include "x/testkit/ui/UiDriver.hpp"
#include <gtest/gtest.h>
#include <QPushButton>
#include <QTimer>
#include <QImage>

// Clicks `button` of the dialog that is about to open
static void answer_with(const char* button)
{
    QTimer::singleShot(50, [button](void) {
        QWidget* dialog = QApplication::activeModalWidget();
        if (dialog != nullptr) x::testkit::UiDriver(*dialog).click(button);
    });
}

static QImage square(void)
{
    QImage image(32, 32, QImage::Format_RGB32);

    image.fill(Qt::black);
    return image;
}

TEST(PairingView, CodeAndItsRenewal)
{
    (void)x::testkit::test_application();
    const x::design::Texts texts;
    int renewed = 0;
    x::ui::PairingView view(texts);

    view.onRenew([&renewed](void) {++renewed;});
    view.setCode("123 456", square(), std::chrono::seconds{60});

    x::testkit::UiDriver driver(view);
    EXPECT_EQ(driver.value("code"), "123 456");
    EXPECT_TRUE(driver.waitText("Expires in "));
    EXPECT_TRUE(driver.get("qr").isVisible());
    driver.click("renew");
    EXPECT_EQ(renewed, 1);
}

TEST(PairingView, ExpiredCode)
{
    (void)x::testkit::test_application();
    const x::design::Texts texts;
    x::ui::PairingView view(texts);

    view.setCode("123 456", square(), std::chrono::seconds{0});

    x::testkit::UiDriver driver(view);
    EXPECT_TRUE(driver.waitText("The code has expired"));
    EXPECT_FALSE(driver.get("qr").isVisible());
}

TEST(PairingView, RevokeAsksFirst)
{
    (void)x::testkit::test_application();
    const x::design::Texts texts;
    QStringList revoked;
    x::ui::PairingView view(texts);

    view.onRevoke([&revoked](const QString& id) {revoked << id;});
    view.setDevices({{"d1", "Phone", "today"}});

    x::testkit::UiDriver driver(view);
    answer_with("no");
    driver.click("revoke-d1");
    EXPECT_TRUE(revoked.isEmpty());
    answer_with("yes");
    driver.click("revoke-d1");
    EXPECT_EQ(revoked, QStringList{"d1"});
}

TEST(PairingView, NoDevice)
{
    (void)x::testkit::test_application();
    const x::design::Texts texts;
    x::ui::PairingView view(texts);

    view.setDevices({{"d1", "Phone", "today"}});
    view.setDevices({});

    x::testkit::UiDriver driver(view);
    EXPECT_EQ(view.findChild<QPushButton*>("revoke-d1"), nullptr);
    EXPECT_TRUE(driver.waitText(texts.get("devices.empty")));
}

TEST(PairingRequest, RefusedByDefault)
{
    (void)x::testkit::test_application();
    const x::design::Texts texts;

    answer_with("accept");
    EXPECT_TRUE(x::ui::ask_pairing(nullptr, texts, "Phone"));
    QTimer::singleShot(50, [](void) {
        QWidget* dialog = QApplication::activeModalWidget();
        if (dialog != nullptr) x::testkit::UiDriver(*dialog).press("Return");
    });
    EXPECT_FALSE(x::ui::ask_pairing(nullptr, texts, "Phone"));
}
