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
##  @file tooltip.cpp

File Description:
##  Closes the tooltips Qt would keep
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/widgets/tooltip.hpp"
#include <QApplication>
#include <QHelpEvent>
#include <QToolTip>
#include <QCursor>

x::ui::TooltipGuard::TooltipGuard(QObject* parent)
: QObject(parent)
{
    this->_watch.setInterval(x::ui::TooltipGuard::WATCH_MS);
    (void)QObject::connect(&this->_watch, &QTimer::timeout, this, [this](void) {this->check_();});
}

void x::ui::TooltipGuard::close_(void)
{
    this->_watch.stop();
    this->_owner = nullptr;
    QToolTip::hideText();
}

void x::ui::TooltipGuard::check_(void)
{
    const bool hovered = this->_owner && this->_owner->isVisible() && this->_owner->rect().contains(this->_owner->mapFromGlobal(QCursor::pos()));

    if (!hovered || !QToolTip::isVisible() || this->_shown.hasExpired(x::ui::TooltipGuard::MAX_MS)) this->close_();
}

bool x::ui::TooltipGuard::eventFilter(QObject* watched, QEvent* event)
{
    const QWidget* widget = qobject_cast<const QWidget*>(watched);

    if (event->type() == QEvent::ToolTip && widget) {
        this->_owner = QApplication::widgetAt(static_cast<const QHelpEvent*>(event)->globalPos());
        this->_shown.start();
        this->_watch.start();
        return false;
    }
    // Nothing shown, or the events of the tooltip itself
    if (!this->_watch.isActive() || (widget && widget->windowType() == Qt::ToolTip)) return false;

    switch (event->type()) {
        case QEvent::ApplicationStateChange:
        case QEvent::WindowDeactivate:
        case QEvent::WindowStateChange:
        case QEvent::Close:
            this->close_();
            break;
        case QEvent::Leave:
        case QEvent::Hide:
            if (widget && (widget == this->_owner || widget->isWindow())) this->close_();
            break;
        case QEvent::Move:
        case QEvent::Resize:
            if (widget && widget->isWindow()) this->close_();
            break;
        default: break;
    }
    return false;
}
