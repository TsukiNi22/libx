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
##  @file input.cpp

File Description:
##  Keys, mouse and input method of the terminal widget
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/terminal/TerminalWidget.hpp"
#include "x/ui/widgets/basics.hpp"
#include <QContextMenuEvent>
#include <QInputMethodEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QScrollBar>
#include <functional>
#include <cstdlib>
#include <QMenu>

static x::term::MouseButton button_of(const Qt::MouseButtons buttons)
{
    if (buttons & Qt::LeftButton) return x::term::MouseButton::Left;
    if (buttons & Qt::MiddleButton) return x::term::MouseButton::Middle;
    if (buttons & Qt::RightButton) return x::term::MouseButton::Right;
    return x::term::MouseButton::None;
}

bool x::ui::TerminalWidget::event(QEvent* event)
{
    // Ctrl+W, Ctrl+K... typed in the terminal are for its application; Ctrl+Shift ones stay for the window
    if (event->type() == QEvent::ShortcutOverride && !this->_readOnly) {
        const QKeyEvent* key = static_cast<const QKeyEvent*>(event);
        const bool window = (key->modifiers() & Qt::ControlModifier) && (key->modifiers() & Qt::ShiftModifier);

        if (!window && x::ui::to_term_key(*key)) {
            event->accept();
            return true;
        }
    }
    return QAbstractScrollArea::event(event);
}

bool x::ui::TerminalWidget::focusNextPrevChild(bool next)
{
    if (this->_readOnly) return QAbstractScrollArea::focusNextPrevChild(next);
    return false;
}

void x::ui::TerminalWidget::keyPressEvent(QKeyEvent* event)
{
    const bool ctrl = event->modifiers() & Qt::ControlModifier;
    const bool shift = event->modifiers() & Qt::ShiftModifier;
    QScrollBar* bar = this->verticalScrollBar();

    // The ways out: Tab alone belongs to the terminal
    if (ctrl && (event->key() == Qt::Key_Tab || event->key() == Qt::Key_Backtab)) {
        (void)QAbstractScrollArea::focusNextPrevChild(event->key() == Qt::Key_Tab && !shift);
        return;
    }
    if (ctrl && shift && event->key() == Qt::Key_C) return this->copySelection();
    if (ctrl && shift && event->key() == Qt::Key_V) return this->paste();
    if (shift && event->key() == Qt::Key_Insert) return this->paste();
    if (shift && event->key() == Qt::Key_PageUp) return bar->setValue(bar->value() - this->_vt.size().rows / 2);
    if (shift && event->key() == Qt::Key_PageDown) return bar->setValue(bar->value() + this->_vt.size().rows / 2);

    const std::optional<x::term::Key> key = x::ui::to_term_key(*event);
    if (this->_readOnly || !key) return QAbstractScrollArea::keyPressEvent(event);

    this->_selected = false;
    this->_mark = -1;
    bar->setValue(bar->maximum()); // typing returns to the live view

    const std::string bytes = x::term::encode_key(*key, this->_vt.modes());
    if (this->_typed && !bytes.empty()) this->_typed({bytes, {}, key, false}); // before the write: no echo yet
    this->send_(bytes);
    this->viewport()->update();
}

void x::ui::TerminalWidget::inputMethodEvent(QInputMethodEvent* event)
{
    const std::string text = event->commitString().toStdString();

    event->accept();
    if (text.empty() || this->_readOnly) return;
    if (this->_typed) this->_typed({text, text, std::nullopt, false});
    this->send_(text);
}

void x::ui::TerminalWidget::sendMouse_(const QPointF& at, const x::term::MouseButton button, const x::term::MouseAction action, const Qt::KeyboardModifiers modifiers)
{
    const QPoint cell = this->cellAt_(at);
    const x::term::Mouse mouse{
        button,
        action,
        {cell.x(), cell.y() - this->verticalScrollBar()->value()},
        static_cast<bool>(modifiers & Qt::ControlModifier),
        static_cast<bool>(modifiers & Qt::AltModifier),
        static_cast<bool>(modifiers & Qt::ShiftModifier),
    };

    this->send_(x::term::encode_mouse(mouse, this->_vt.modes()));
}

void x::ui::TerminalWidget::mousePressEvent(QMouseEvent* event)
{
    this->setFocus(Qt::MouseFocusReason);
    if (this->_mark >= 0) {
        this->_mark = -1;
        this->viewport()->update();
    }
    // An application asking for the mouse gets it, Shift keeps the local selection
    if (this->_vt.modes().mouse() && !this->_readOnly && !(event->modifiers() & Qt::ShiftModifier))
        return this->sendMouse_(event->position(), button_of(event->button()), x::term::MouseAction::Press, event->modifiers());
    if (event->button() == Qt::MiddleButton) return this->paste();
    if (event->button() != Qt::LeftButton) return;

    this->_from = this->cellAt_(event->position());
    this->_to = this->_from;
    this->_selecting = true;
    this->_selected = false;
    this->viewport()->update();
}

void x::ui::TerminalWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (this->_selecting) {
        this->_to = this->cellAt_(event->position());
        this->_selected = this->_to != this->_from;
        this->viewport()->update();
        return;
    }
    if (this->_vt.modes().mouse() && !this->_readOnly && !(event->modifiers() & Qt::ShiftModifier))
        this->sendMouse_(event->position(), button_of(event->buttons()), x::term::MouseAction::Move, event->modifiers());
}

void x::ui::TerminalWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (this->_selecting) {
        this->_selecting = false;
        if (this->_selected) this->copySelection(); // X11 habit: selecting copies
        return;
    }
    if (this->_vt.modes().mouse() && !this->_readOnly && !(event->modifiers() & Qt::ShiftModifier))
        this->sendMouse_(event->position(), button_of(event->button()), x::term::MouseAction::Release, event->modifiers());
}

void x::ui::TerminalWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (this->_vt.modes().mouse() && !this->_readOnly && !(event->modifiers() & Qt::ShiftModifier))
        return this->sendMouse_(event->position(), button_of(event->button()), x::term::MouseAction::Press, event->modifiers());

    // The word under the pointer
    const QPoint cell = this->cellAt_(event->position());
    const std::span<const x::term::Cell> row = this->row_(cell.y());
    const std::function<bool(const int)> word = [&row](const int x) {
        const char32_t ch = row[static_cast<std::size_t>(x)].ch;
        return ch != U' ' && ch != U'"' && ch != U'\'' && ch != U'(' && ch != U')';
    };
    int from = cell.x();
    int to = cell.x();

    if (cell.x() >= static_cast<int>(row.size()) || !word(cell.x())) return;
    while (from > 0 && word(from - 1))
        --from;
    while (to + 1 < static_cast<int>(row.size()) && word(to + 1))
        ++to;
    this->_from = {from, cell.y()};
    this->_to = {to, cell.y()};
    this->_selected = true;
    this->copySelection();
    this->viewport()->update();
}

void x::ui::TerminalWidget::wheelEvent(QWheelEvent* event)
{
    const int delta = event->angleDelta().y();

    if (!this->_vt.modes().mouse() || this->_readOnly || (event->modifiers() & Qt::ShiftModifier))
        return QAbstractScrollArea::wheelEvent(event);
    if (delta == 0) return;
    const x::term::MouseButton button = delta > 0 ? x::term::MouseButton::WheelUp : x::term::MouseButton::WheelDown;
    this->sendMouse_(event->position(), button, x::term::MouseAction::Press, event->modifiers());
    event->accept();
}

void x::ui::TerminalWidget::contextMenuEvent(QContextMenuEvent* event)
{
    // The right button belongs to the application asking for the mouse; the menu key always opens the menu
    if (this->_vt.modes().mouse() && !this->_readOnly && event->reason() == QContextMenuEvent::Mouse && !(event->modifiers() & Qt::ShiftModifier)) return;

    const x::design::Texts texts(this->_language);
    QMenu menu(this);
    QAction* copy = menu.addAction(x::ui::translate(texts, "action.copy"));
    QAction* paste = menu.addAction(x::ui::translate(texts, "action.paste"));

    copy->setShortcut(QKeySequence("Ctrl+Shift+C"));
    copy->setEnabled(this->_selected);
    paste->setShortcut(QKeySequence("Ctrl+Shift+V"));
    paste->setEnabled(!this->_readOnly);
    (void)QObject::connect(copy, &QAction::triggered, &menu, [this](void) {this->copySelection();});
    (void)QObject::connect(paste, &QAction::triggered, &menu, [this](void) {this->paste();});
    (void)menu.exec(event->globalPos());
}
