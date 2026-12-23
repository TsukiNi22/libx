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
##  The icon of the system tray and its menu
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/widgets/basics.hpp"
#include "x/ui/theme/icons.hpp"
#include "x/ui/tray/Tray.hpp"
#include <QPainter>

x::ui::Tray::Tray(const QIcon& icon, QWidget* window, const x::design::Texts& texts, std::function<void(void)> quit)
: _menu{std::make_unique<QMenu>()}, _base{icon}, _window{window}
{
    QAction* show = this->_menu->addAction(x::ui::translate(texts, "tray.show"));
    (void)this->_menu->addSeparator();
    this->_end = this->_menu->addSeparator();
    QAction* end = this->_menu->addAction(x::ui::translate(texts, "action.quit"));

    show->setObjectName("show");
    end->setObjectName("quit");
    (void)QObject::connect(show, &QAction::triggered, this->_menu.get(), [this](void) {this->raise_();});
    (void)QObject::connect(end, &QAction::triggered, this->_menu.get(), [quit = std::move(quit)](void) {if (quit) quit();});
    this->_icon.setIcon(this->_base);
    this->_icon.setContextMenu(this->_menu.get());
    (void)QObject::connect(&this->_icon, &QSystemTrayIcon::activated, this->_menu.get(), [this](const QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) this->raise_();
    });
}

void x::ui::Tray::raise_(void) const
{
    if (this->_window == nullptr) return;
    this->_window->setWindowState(this->_window->windowState() & ~Qt::WindowMinimized);
    this->_window->show();
    this->_window->raise();
    this->_window->activateWindow();
}

QAction* x::ui::Tray::add(const QString& text, std::function<void(void)> run)
{
    QAction* action = new QAction(text, this->_menu.get());

    (void)QObject::connect(action, &QAction::triggered, this->_menu.get(), [run = std::move(run)](void) {if (run) run();});
    this->_menu->insertAction(this->_end, action);
    return action;
}

QAction* x::ui::Tray::addCheck(const QString& text, const bool checked, std::function<void(bool)> changed)
{
    QAction* action = new QAction(text, this->_menu.get());

    action->setCheckable(true);
    action->setChecked(checked);
    (void)QObject::connect(action, &QAction::toggled, this->_menu.get(), [changed = std::move(changed)](const bool value) {if (changed) changed(value);});
    this->_menu->insertAction(this->_end, action);
    return action;
}

void x::ui::Tray::setStatus(const QColor& color)
{
    if (!color.isValid()) {
        this->_icon.setIcon(this->_base);
        return;
    }

    QPixmap pixmap = this->_base.pixmap(64, 64);
    QPainter painter(&pixmap);
    const int side = pixmap.width() * 7 / 16;

    painter.drawPixmap(pixmap.width() - side, pixmap.height() - side, x::ui::dot_pixmap(color, side));
    painter.end();
    this->_icon.setIcon(QIcon(pixmap));
}

bool x::ui::Tray::show(void)
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) return false;
    this->_icon.show();
    return true;
}
