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
##  The pairing code, its QR image and the paired devices
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/widgets/PairingView.hpp"
#include "x/ui/widgets/controls.hpp"
#include "x/ui/widgets/basics.hpp"
#include <QHeaderView>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QShortcut>
#include <algorithm>

x::ui::PairingView::PairingView(const x::design::Texts& texts, QWidget* parent)
: QWidget(parent), _texts{texts}
{
    QVBoxLayout* page = new QVBoxLayout(this);
    QVBoxLayout* body = nullptr;
    QFrame* pairing = x::ui::make_panel(x::ui::translate(texts, "pairing.title"), body, this);
    QPushButton* renew = x::ui::make_button(x::ui::translate(texts, "pairing.renew"), x::ui::ButtonKind::Normal, std::nullopt, pairing);

    page->setContentsMargins(0, 0, 0, 0);
    page->setSpacing(x::design::metric::gap);

    this->_code = x::ui::make_label({}, x::ui::Role::Code, pairing);
    this->_code->setAccessibleName(x::ui::translate(texts, "pairing.code"));
    this->_code->setAlignment(Qt::AlignCenter);
    this->_qr = new QLabel(pairing);
    this->_qr->setObjectName("qr");
    this->_qr->setAlignment(Qt::AlignCenter);
    this->_qr->setAccessibleName(x::ui::translate(texts, "pairing.qr"));
    this->_qr->setToolTip(x::ui::translate(texts, "pairing.scan"));
    this->_left = x::ui::make_label({}, x::ui::Role::Muted, pairing);
    this->_left->setAlignment(Qt::AlignCenter);
    renew->setObjectName("renew");

    body->addWidget(x::ui::make_label(x::ui::translate(texts, "pairing.scan"), x::ui::Role::Muted, pairing));
    body->addWidget(this->_qr, 0, Qt::AlignHCenter);
    body->addWidget(this->_code, 0, Qt::AlignHCenter);
    body->addWidget(this->_left);
    body->addWidget(renew, 0, Qt::AlignHCenter);
    page->addWidget(pairing);

    QVBoxLayout* list = nullptr;
    QFrame* devices = x::ui::make_panel(x::ui::translate(texts, "devices.title"), list, this);
    this->_none = x::ui::make_label(x::ui::translate(texts, "devices.empty"), x::ui::Role::Muted, devices);
    this->_devices = new QTreeWidget(devices);
    this->_devices->setHeaderLabels({x::ui::translate(texts, "devices.name"), x::ui::translate(texts, "devices.last-seen"), {}});
    this->_devices->setAccessibleName(x::ui::translate(texts, "devices.title"));
    this->_devices->setRootIsDecorated(false);
    this->_devices->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    this->_devices->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    this->_devices->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    this->_devices->header()->setStretchLastSection(false);
    x::ui::decorate_view(this->_devices);
    this->_devices->hide();
    list->addWidget(this->_none);
    list->addWidget(this->_devices);
    page->addWidget(devices, 1);

    // Delete on a row is the button of the row
    QShortcut* remove = new QShortcut(QKeySequence::Delete, this->_devices);
    remove->setContext(Qt::WidgetShortcut);
    (void)QObject::connect(remove, &QShortcut::activated, this, [this](void) {
        QTreeWidgetItem* item = this->_devices->currentItem();
        QPushButton* button = item == nullptr ? nullptr : qobject_cast<QPushButton*>(this->_devices->itemWidget(item, 2));
        if (button != nullptr) button->click();
    });

    this->_tick.setInterval(1000);
    (void)QObject::connect(&this->_tick, &QTimer::timeout, this, [this](void) {this->count_();});
    (void)QObject::connect(renew, &QPushButton::clicked, this, [this](void) {if (this->_renew) this->_renew();});
}

void x::ui::PairingView::count_(void)
{
    const qint64 seconds = (this->_expiry.remainingTime() + 999) / 1000;

    if (seconds <= 0) {
        this->_tick.stop();
        this->_qr->hide();
        x::ui::set_tone(this->_code, x::ui::Tone::Muted);
        this->_left->setText(x::ui::translate(this->_texts, "pairing.expired"));
        return;
    }

    const std::string number = std::to_string(seconds);
    this->_left->setText(QString::fromStdString(this->_texts.get("pairing.expires", {{"seconds", number}})));
}

void x::ui::PairingView::setCode(const QString& code, const QImage& qr, const std::chrono::seconds left)
{
    const bool shown = !code.isEmpty();

    this->_code->setText(code);
    this->_code->setVisible(shown);
    x::ui::set_tone(this->_code, x::ui::Tone::Normal);
    this->_qr->setPixmap(QPixmap::fromImage(qr));
    this->_qr->setVisible(shown && !qr.isNull());
    this->_left->setVisible(shown);
    this->_tick.stop();
    if (!shown) return;
    this->_expiry.setRemainingTime(left);
    this->_tick.start();
    this->count_();
}

void x::ui::PairingView::setDevices(const std::vector<x::ui::PairedDevice>& devices)
{
    this->_devices->clear();
    for (const x::ui::PairedDevice& device: devices) {
        QTreeWidgetItem* item = new QTreeWidgetItem(this->_devices, {device.name, device.lastSeen});
        QPushButton* revoke = x::ui::make_button(x::ui::translate(this->_texts, "devices.revoke"), x::ui::ButtonKind::Danger, std::nullopt, this->_devices);

        revoke->setObjectName("revoke-" + device.id);
        revoke->setAccessibleName(revoke->text() + " " + device.name);
        (void)QObject::connect(revoke, &QPushButton::clicked, this, [this, id = device.id, name = device.name](void) {
            const std::string shown = name.toStdString();
            const QString question = QString::fromStdString(this->_texts.get("devices.revoke.ask", {{"name", shown}}));

            if (!x::ui::confirm(this, this->_texts, x::ui::translate(this->_texts, "devices.revoke"), question, true)) return;
            if (this->_revoke) this->_revoke(id);
        });
        this->_devices->setItemWidget(item, 2, revoke);
    }
    this->_none->setVisible(devices.empty());
    this->_devices->setVisible(!devices.empty());
}

bool x::ui::ask_pairing(QWidget* parent, const x::design::Texts& texts, const QString& device)
{
    const std::string name = device.toStdString();
    QMessageBox box(parent);

    box.setObjectName("pairing-request");
    box.setWindowTitle(x::ui::translate(texts, "pairing.title"));
    box.setTextFormat(Qt::PlainText); // the name comes from the other side
    box.setText(QString::fromStdString(texts.get("pairing.request", {{"name", name}})));
    box.setIcon(QMessageBox::Question);

    QPushButton* accept = box.addButton(x::ui::translate(texts, "pairing.accept"), QMessageBox::AcceptRole);
    QPushButton* refuse = box.addButton(x::ui::translate(texts, "pairing.refuse"), QMessageBox::RejectRole);
    accept->setObjectName("accept");
    refuse->setObjectName("refuse");
    box.setDefaultButton(refuse);
    box.setEscapeButton(refuse);
    (void)box.exec();
    return box.clickedButton() == accept;
}
