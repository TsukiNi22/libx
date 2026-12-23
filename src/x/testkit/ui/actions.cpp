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
##  @file actions.cpp

File Description:
##  What a user does: click, type, press, choose, and the same from a script
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/ui/UiDriver.hpp"
#include <QAbstractItemView>
#include <QRadioButton>
#include <QKeySequence>
#include <QTabWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QTest>

static constexpr int INDICATOR = 10; // x of the box of a check box: its centre may be outside of what answers

// A hidden or disabled widget can not be used
static void check_usable(const QWidget& widget, std::string_view target)
{
    if (!widget.isVisible())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "UiDriver: hidden: " + std::string(target));
    if (!widget.isEnabled())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "UiDriver: disabled: " + std::string(target));
}

static std::string field(const x::app::Value& command, const char* key)
{
    if (!command.is_object() || !command.contains(key) || !command[key].is_string())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, std::string("UiDriver: a command needs \"") + key + "\"");
    return command[key].get<std::string>();
}

_noreturn static void unknown_item(std::string_view target, std::string_view item)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownKey,
        "UiDriver: no \"" + std::string(item) + "\" in: " + std::string(target));
}

void x::testkit::UiDriver::click(std::string_view target)
{
    QWidget& widget = this->get(target);
    QPoint at; // null: the centre

    check_usable(widget, target);
    if (qobject_cast<QCheckBox*>(&widget) != nullptr || qobject_cast<QRadioButton*>(&widget) != nullptr)
        at = QPoint(INDICATOR, widget.height() / 2);
    QTest::mouseClick(&widget, Qt::LeftButton, Qt::NoModifier, at);
    QCoreApplication::processEvents();
}

void x::testkit::UiDriver::type(std::string_view target, std::string_view text)
{
    QWidget& widget = this->get(target);

    check_usable(widget, target);
    widget.setFocus(Qt::OtherFocusReason);

    QWidget* receiver = widget.focusProxy() != nullptr ? widget.focusProxy() : &widget; // editable combo box
    for (const char32_t code: QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size())).toStdU32String()) {
        if (code == U'\n') QTest::keyClick(receiver, Qt::Key_Return);
        else if (code == U'\t') QTest::keyClick(receiver, Qt::Key_Tab);
        else if (code >= 0x20 && code < 0x7f) QTest::keyClick(receiver, static_cast<char>(code));
        else QTest::sendKeyEvent(QTest::Click, receiver, Qt::Key_unknown, QString::fromUcs4(&code, 1), Qt::NoModifier);
    }
    QCoreApplication::processEvents();
}

void x::testkit::UiDriver::press(std::string_view keys)
{
    const QKeySequence sequence(QString::fromUtf8(keys.data(), static_cast<qsizetype>(keys.size())), QKeySequence::PortableText);

    if (sequence.isEmpty() || sequence[0].key() == Qt::Key_unknown)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "UiDriver: unknown keys: " + std::string(keys));

    QWidget* focused = QApplication::focusWidget();
    QTest::keySequence(focused != nullptr ? focused : &this->window_(), sequence);
    QCoreApplication::processEvents();
}

void x::testkit::UiDriver::choose(std::string_view target, std::string_view item)
{
    QWidget& widget = this->get(target);
    const QString wanted = QString::fromUtf8(item.data(), static_cast<qsizetype>(item.size()));

    check_usable(widget, target);
    if (QComboBox* combo = qobject_cast<QComboBox*>(&widget)) {
        const int index = combo->findText(wanted);
        if (index < 0) unknown_item(target, item);
        combo->setCurrentIndex(index);
        // Emitted by a choice of the user only
        Q_EMIT combo->activated(index);
        Q_EMIT combo->textActivated(wanted);
    } else if (QAbstractItemView* view = qobject_cast<QAbstractItemView*>(&widget)) {
        const QModelIndexList found = view->model() == nullptr ? QModelIndexList{}
            : view->model()->match(view->model()->index(0, 0), Qt::DisplayRole, wanted, 1, Qt::MatchFixedString | Qt::MatchCaseSensitive);
        if (found.isEmpty()) unknown_item(target, item);
        view->scrollTo(found.front());
        QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->visualRect(found.front()).center());
    } else if (QTabWidget* tabs = qobject_cast<QTabWidget*>(&widget)) {
        int index = 0;
        while (index < tabs->count() && tabs->tabText(index).remove(QLatin1Char('&')) != wanted) ++index;
        if (index == tabs->count()) unknown_item(target, item);
        tabs->setCurrentIndex(index);
    } else {
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "UiDriver: nothing to choose in: " + std::string(target));
    }
    QCoreApplication::processEvents();
}

x::app::Value x::testkit::UiDriver::run(const x::app::Value& command)
{
    const std::string action = field(command, "do");

    if (action == "click") this->click(field(command, "target"));
    else if (action == "type") this->type(field(command, "target"), field(command, "text"));
    else if (action == "press") this->press(field(command, "keys"));
    else if (action == "choose") this->choose(field(command, "target"), field(command, "item"));
    else if (action == "screenshot") this->screenshot(field(command, "file"));
    else if (action == "value") return this->value(field(command, "target"));
    else if (action == "wait") return this->waitText(field(command, "text"));
    else if (action == "tree") return this->tree();
    else if (action == "tab_order") return this->tabOrder();
    else if (action == "unnamed") return this->unnamed();
    else throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "UiDriver: unknown command: " + action);
    return nullptr;
}
