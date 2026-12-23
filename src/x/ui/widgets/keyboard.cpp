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
##  @file keyboard.cpp

File Description:
##  Keyboard navigation of every window and the shortcuts of the design
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/ui/widgets/keyboard.hpp"
#include "x/ui/widgets/tooltip.hpp"
#include <QAbstractButton>
#include <QToolButton>
#include <QShortcut>
#include <QKeyEvent>
#include <algorithm>
#include <QToolBar>

namespace {

/*
 * Enter / Return clicks the focused button (or opens its menu), the arrows move along a toolbar or a segmented
 * choice (Home / End: its ends), the buttons of the toolbars are reached with Tab
*/
class KeyboardNavigation final: public QObject {
    private:
        // ---------- Pre-Function -------- //
        static bool move_(const QWidget* focused, const int key)
        {
            QWidget* row = focused->parentWidget();
            QList<QWidget*> list;

            const bool segmented = row && row->objectName() == "segmented";

            if (!row || (!segmented && !qobject_cast<QToolBar*>(row))) return false;
            // In a segmented row Qt leaves the Tab focus to the checked button only: every button is reached
            for (QWidget* w: row->findChildren<QWidget*>(Qt::FindDirectChildrenOnly))
                if (w->isVisible() && w->isEnabled() && (segmented || (w->focusPolicy() & Qt::TabFocus))) list << w;
            std::ranges::sort(list, {}, [](const QWidget* w) {return w->x();});

            qsizetype at = list.indexOf(focused);
            if (at < 0 || list.size() < 2) return false;
            if (key == Qt::Key_Home) at = 0;
            else if (key == Qt::Key_End) at = list.size() - 1;
            else at = (at + (key == Qt::Key_Right ? 1 : list.size() - 1)) % list.size();
            list[at]->setFocus(Qt::TabFocusReason);
            return true;
        }

    public:
        // ---------- Pre-Function -------- //
        bool eventFilter(QObject* watched, QEvent* event) override
        {
            QAbstractButton* button = qobject_cast<QAbstractButton*>(watched);
            QToolButton* tool = qobject_cast<QToolButton*>(watched);

            if (event->type() == QEvent::Polish && tool && tool->focusPolicy() == Qt::NoFocus && qobject_cast<QToolBar*>(tool->parentWidget()))
                tool->setFocusPolicy(Qt::TabFocus);
            if (event->type() != QEvent::KeyPress || !button || !button->hasFocus()) return false;

            const QKeyEvent* key = static_cast<const QKeyEvent*>(event);
            if (key->modifiers() & ~Qt::KeypadModifier) return false;
            if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) {
                if (tool && tool->menu()) tool->showMenu();
                else button->animateClick();
                return true;
            }
            if (key->key() == Qt::Key_Left || key->key() == Qt::Key_Right || key->key() == Qt::Key_Home || key->key() == Qt::Key_End)
                return KeyboardNavigation::move_(button, key->key());
            return false;
        }

        // ---------- Constructor --------- //
        using QObject::QObject;
};

} // namespace

void x::ui::install_keyboard(QApplication& app)
{
    if (app.property("x.keyboard").toBool()) return;
    app.setProperty("x.keyboard", true);
    app.installEventFilter(new KeyboardNavigation(&app));
    app.installEventFilter(new x::ui::TooltipGuard(&app));
}

QList<QKeySequence> x::ui::key_sequences(std::string_view keys)
{
    QList<QKeySequence> sequences;

    for (const std::string_view key: x::design::split_keys(keys)) {
        const QKeySequence sequence(QString::fromUtf8(key.data(), static_cast<qsizetype>(key.size())), QKeySequence::PortableText);
        if (!sequence.isEmpty()) sequences << sequence;
    }
    return sequences;
}

void x::ui::add_shortcut(QWidget* window, const x::design::Shortcut& shortcut, std::function<void(void)> run)
{
    for (const QKeySequence& sequence: x::ui::key_sequences(shortcut.keys)) {
        QShortcut* added = new QShortcut(sequence, window);
        added->setContext(Qt::WindowShortcut);
        (void)QObject::connect(added, &QShortcut::activated, window, run);
    }
}

void x::ui::add_shortcut(QWidget* window, std::string_view id, std::function<void(void)> run)
{
    const x::design::Shortcut* shortcut = x::design::find_shortcut(id);

    if (shortcut == nullptr)
        throw utils::exception::ErrorException(utils::exception::InternalCode::UnknownKey, "Unknown shortcut: " + std::string(id));
    x::ui::add_shortcut(window, *shortcut, std::move(run));
}
