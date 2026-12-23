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
##  Window of the driver, search of a widget and waits
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/ui/UiDriver.hpp"
#include "x/testkit/ui/probe.hpp"
#include <algorithm>
#include <QTest>

// The window then every widget inside it
static QList<QWidget*> widgets_of(QWidget& window)
{
    QList<QWidget*> widgets = window.findChildren<QWidget*>();

    widgets.prepend(&window);
    return widgets;
}

x::testkit::UiDriver::UiDriver(QWidget& window)
: _window{&window}
{
    if (!window.isVisible()) window.show();
    // Shortcuts and focus need an active window
    window.activateWindow();
    (void)QTest::qWaitForWindowExposed(&window);
}

QWidget& x::testkit::UiDriver::window_(void) const
{
    if (this->_window.isNull())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "UiDriver: the window is destroyed");
    return *this->_window;
}

QWidget* x::testkit::UiDriver::find(std::string_view target) const
{
    const QList<QWidget*> widgets = widgets_of(this->window_());
    const QString wanted = QString::fromUtf8(target.data(), static_cast<qsizetype>(target.size()));
    const std::function<QWidget*(const std::function<bool(const QWidget&)>&)> first = [&widgets](const std::function<bool(const QWidget&)>& match) {
        const auto it = std::ranges::find_if(widgets, [&match](const QWidget* widget) {return widget->isVisible() && match(*widget);});
        return it == widgets.end() ? nullptr : *it;
    };

    if (QWidget* found = first([&wanted](const QWidget& widget) {return widget.objectName() == wanted;})) return found;
    if (QWidget* found = first([&wanted](const QWidget& widget) {return widget.accessibleName() == wanted;})) return found;
    if (QWidget* found = first([&target](const QWidget& widget) {return x::testkit::probe::text_of(widget) == target;})) return found;

    // A hidden one only by its objectName: an action on it says it is hidden
    const auto it = std::ranges::find(widgets, wanted, &QWidget::objectName);
    return it == widgets.end() ? nullptr : *it;
}

QWidget& x::testkit::UiDriver::get(std::string_view target) const
{
    QWidget* found = this->find(target);

    if (found == nullptr)
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownKey, "UiDriver: no widget: " + std::string(target));
    return *found;
}

bool x::testkit::UiDriver::wait(const std::function<bool(void)>& done, const std::chrono::milliseconds timeout) const
{
    const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now() + timeout;

    while (true) {
        QCoreApplication::processEvents();
        if (done()) return true;
        // Too late
        if (std::chrono::steady_clock::now() >= end) return false;
        QTest::qWait(10);
    }
}

bool x::testkit::UiDriver::waitText(std::string_view text, const std::chrono::milliseconds timeout) const
{
    return this->wait([this, text](void) {
        return std::ranges::any_of(widgets_of(this->window_()), [text](const QWidget* widget) {
            return widget->isVisible() && x::testkit::probe::text_of(*widget).find(text) != std::string::npos;
        });
    }, timeout);
}
