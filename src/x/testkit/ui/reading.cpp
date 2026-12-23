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
##  @file reading.cpp

File Description:
##  What a user sees of the window, and what the keyboard and a screen reader get of it
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/ui/UiDriver.hpp"
#include "x/testkit/ui/probe.hpp"
#include <QAbstractItemView>
#include <QAbstractButton>
#include <QAbstractSlider>
#include <QProgressBar>
#include <QScrollArea>
#include <QAccessible>
#include <algorithm>
#include <QTest>

static constexpr std::size_t MAX_TAB_STEPS = 200; // of a focus chain that never loops

static x::app::Value node(const QWidget& widget)
{
    const QString name = widget.objectName().isEmpty() ? widget.accessibleName() : widget.objectName();
    x::app::Value children = x::app::Value::array();

    for (const QWidget* child: widget.findChildren<QWidget*>(Qt::FindDirectChildrenOnly))
        if (child->isVisible()) children.push_back(node(*child));
    return x::app::Value{
        {"class", widget.metaObject()->className()},
        {"name", name.toStdString()},
        {"text", x::testkit::probe::text_of(widget)},
        {"enabled", widget.isEnabled()},
        {"children", std::move(children)},
    };
}

std::string x::testkit::UiDriver::value(std::string_view target) const
{
    QWidget& widget = this->get(target);

    if (const QAbstractButton* button = qobject_cast<const QAbstractButton*>(&widget); button != nullptr && button->isCheckable())
        return button->isChecked() ? "true" : "false";
    if (const QAbstractSlider* slider = qobject_cast<const QAbstractSlider*>(&widget)) return std::to_string(slider->value());
    if (const QProgressBar* progress = qobject_cast<const QProgressBar*>(&widget)) return std::to_string(progress->value());
    if (const QAbstractItemView* view = qobject_cast<const QAbstractItemView*>(&widget))
        return view->currentIndex().data().toString().toStdString();
    return x::testkit::probe::text_of(widget);
}

x::app::Value x::testkit::UiDriver::tree(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (node is private to this file)
{
    return node(this->window_());
}

void x::testkit::UiDriver::screenshot(const std::filesystem::path& file) const
{
    if (!this->window_().grab().save(QString::fromStdString(file.string()), "PNG"))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "UiDriver: can not write: " + file.string());
}

std::vector<std::string> x::testkit::UiDriver::tabOrder(void)
{
    QWidget& window = this->window_();
    std::vector<const QWidget*> seen;
    std::vector<std::string> order;

    // From the start of the window
    if (QWidget* focused = QApplication::focusWidget()) focused->clearFocus();
    while (seen.size() < MAX_TAB_STEPS) {
        QWidget* focused = QApplication::focusWidget();
        QTest::keyClick(focused != nullptr ? focused : &window, Qt::Key_Tab);

        const QWidget* reached = QApplication::focusWidget();
        // Back to one already seen (the whole round), or the focus is nowhere
        if (reached == nullptr || std::ranges::find(seen, reached) != seen.end()) break;
        seen.push_back(reached);
        order.push_back(x::testkit::probe::name_of(*reached));
    }
    return order;
}

std::vector<std::string> x::testkit::UiDriver::unnamed(void) const
{
    std::vector<std::string> classes;

    for (QWidget* widget: this->window_().findChildren<QWidget*>()) {
        // A container and a widget that gives its focus away are not read
        if (!widget->isVisible() || widget->focusPolicy() == Qt::NoFocus || widget->focusProxy() != nullptr) continue;
        if (widget->metaObject() == &QScrollArea::staticMetaObject) continue;

        // What a screen reader is given: accessible name, label of a buddy, text
        QAccessibleInterface* read = QAccessible::queryAccessibleInterface(widget);
        if (read == nullptr || read->text(QAccessible::Name).isEmpty())
            classes.push_back(widget->metaObject()->className());
    }
    return classes;
}
