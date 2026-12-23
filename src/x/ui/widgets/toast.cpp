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
##  @file toast.cpp

File Description:
##  A short message at the bottom of a window
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/widgets/controls.hpp"
#include <QAccessible>
#include <algorithm>
#include <QPointer>
#include <QTimer>

void x::ui::show_toast(QWidget* window, const QString& text, const x::ui::Tone tone, const int milliseconds)
{
    QWidget* top = window->window();

    // One at a time: the last message replaces the one shown
    delete top->findChild<QLabel*>("toast", Qt::FindDirectChildrenOnly);

    QLabel* toast = new QLabel(text, top);
    toast->setObjectName("toast");
    toast->setTextFormat(Qt::PlainText);
    toast->setWordWrap(true);
    toast->setAttribute(Qt::WA_TransparentForMouseEvents);
    x::ui::set_tone(toast, tone);

    const int width = std::min(toast->sizeHint().width() + 32, std::max(top->width() - 32, 120));
    toast->setFixedWidth(width);
    toast->adjustSize();
    toast->move((top->width() - width) / 2, top->height() - toast->height() - 24);
    toast->show();
    toast->raise();

    QAccessibleEvent alert(toast, QAccessible::Alert);
    QAccessible::updateAccessibility(&alert);

    QTimer::singleShot(milliseconds, toast, [toast](void) {toast->deleteLater();});
}
