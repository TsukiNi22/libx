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
##  @file TerminalWidget.cpp

File Description:
##  Content of the terminal widget: bytes or session in, history, selection and clipboard
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/ui/terminal/TerminalWidget.hpp"
#include "x/ui/theme/Theme.hpp"
#include <QGuiApplication>
#include <QFontMetrics>
#include <QScrollBar>
#include <QClipboard>
#include <algorithm>

x::ui::TerminalWidget::TerminalWidget(QWidget* parent, const std::size_t history)
: QAbstractScrollArea(parent), _vt{x::term::Size{80, 24}, history}
{
    QFont font(x::ui::monospace_family());

    font.setStyleHint(QFont::TypeWriter);
    font.setPointSizeF(11.0);
    this->viewport()->setFont(font);
    this->viewport()->setCursor(Qt::IBeamCursor);
    this->viewport()->setAttribute(Qt::WA_OpaquePaintEvent);
    this->setFocusPolicy(Qt::StrongFocus);
    this->setAttribute(Qt::WA_InputMethodEnabled);
    this->setFrameShape(QFrame::NoFrame);
    this->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    this->setAccessibleName("Terminal");
    this->setMinimumSize(200, 120);
    this->measure_();

    this->_repaint.setSingleShot(true);
    this->_repaint.setInterval(8);
    (void)QObject::connect(&this->_repaint, &QTimer::timeout, this, [this](void) {this->refresh_();});
    x::ui::Theme::onChange(this, [this](void) {this->viewport()->update();});
}

x::ui::TerminalWidget::~TerminalWidget()
{
    this->unfollow();
}

void x::ui::TerminalWidget::measure_(void)
{
    const QFontMetrics metrics(this->viewport()->font());

    this->_cellWidth = std::max(metrics.horizontalAdvance(QChar('M')), 1);
    this->_cellHeight = std::max(metrics.height(), 1);
    this->_ascent = metrics.ascent();
}

void x::ui::TerminalWidget::setPointSize(const double size)
{
    QFont font = this->viewport()->font();

    font.setPointSizeF(size);
    this->viewport()->setFont(font);
    this->measure_();
    QResizeEvent resized(this->viewport()->size(), this->viewport()->size());
    this->resizeEvent(&resized);
    this->viewport()->update();
}

void x::ui::TerminalWidget::feed(std::string_view bytes)
{
    this->_vt.feed(bytes);

    // The answers to the reports: the session sends its own, a fed terminal sends them here
    const std::string replies = this->_vt.takeReplies();
    if (!this->_session && !replies.empty()) this->send_(replies);
    if (!this->_repaint.isActive()) this->_repaint.start();
}

void x::ui::TerminalWidget::follow(std::shared_ptr<x::term::Session> session)
{
    this->unfollow();
    if (!session) return;
    this->_session = std::move(session);
    this->_relay = std::make_shared<x::ui::TerminalRelay>();
    this->_relay->widget = this;

    if (!this->_fixedSize) this->_session->resize(this->_vt.size());
    const x::term::SessionOutput first = this->_session->attach();
    this->_offset = first.next;
    this->_vt.reset();
    this->feed(first.data);

    // Told from the thread of the session: the work is posted to the one of the widget
    this->_session->listen([relay = this->_relay](void) {
        const std::lock_guard lock(relay->mutex);

        if (relay->widget == nullptr) return;
        QMetaObject::invokeMethod(relay->widget, [relay](void) {
            if (relay->widget != nullptr) static_cast<x::ui::TerminalWidget*>(relay->widget)->drain_();
        }, Qt::QueuedConnection);
    });
    this->drain_(); // written between the attach and the listener
}

void x::ui::TerminalWidget::unfollow(void)
{
    if (!this->_session) return;
    {
        const std::lock_guard lock(this->_relay->mutex);
        this->_relay->widget = nullptr;
    }
    this->_session->listen({});
    this->_session.reset();
    this->_relay.reset();
}

void x::ui::TerminalWidget::drain_(void)
{
    if (!this->_session) return;
    while (true) {
        x::term::SessionOutput output = this->_session->read(this->_offset);

        // Too late, the oldest bytes are gone: the screen is taken again as a whole
        if (output.from > this->_offset) {
            output = this->_session->attach();
            this->_vt.reset();
        }
        this->_offset = output.next;
        // Nothing more for now
        if (output.data.empty()) break;
        this->feed(output.data);
    }
}

void x::ui::TerminalWidget::refresh_(void)
{
    QScrollBar* bar = this->verticalScrollBar();
    const bool bottom = bar->value() == bar->maximum(); // follows the output, else the history is being read
    const int history = static_cast<int>(this->_vt.history());

    bar->setRange(0, history);
    bar->setPageStep(this->_vt.size().rows);
    if (bottom) bar->setValue(history);
    if (this->_vt.title() != this->_title) {
        this->_title = this->_vt.title();
        if (this->_titled) this->_titled(QString::fromStdString(this->_title));
    }
    this->viewport()->update();
}

void x::ui::TerminalWidget::setGridSize(const x::term::Size size)
{
    this->_fixedSize = true;
    this->_vt.resize(size);
    this->refresh_();
}

void x::ui::TerminalWidget::setReadOnly(const bool read_only)
{
    this->_readOnly = read_only;
    this->viewport()->setCursor(read_only ? Qt::ArrowCursor : Qt::IBeamCursor);
    this->viewport()->update();
}

void x::ui::TerminalWidget::send_(const std::string& bytes)
{
    if (this->_readOnly || bytes.empty()) return;
    if (!this->_session) {
        if (this->_input) this->_input(bytes);
        return;
    }
    if (!this->_session->exitCode()) {
        try {
            this->_session->write(bytes);
            return;
        } catch (const utils::exception::IException&) {
            // Its input is full: told below, an exception must not leave a Qt event
        }
    }
    if (this->_refused) this->_refused(bytes);
}

std::span<const x::term::Cell> x::ui::TerminalWidget::row_(const int row) const
{
    const int history = static_cast<int>(this->_vt.history());

    if (row < history) return this->_vt.historyRow(static_cast<std::size_t>(std::max(row, 0)));
    return this->_vt.screen().row(row - history);
}

QPoint x::ui::TerminalWidget::cellAt_(const QPointF& at) const
{
    const int x = std::clamp(static_cast<int>((at.x() - x::design::metric::gap_s) / this->_cellWidth), 0, this->_vt.size().cols - 1);
    const int y = std::clamp(static_cast<int>((at.y() - x::design::metric::gap_s) / this->_cellHeight), 0, this->_vt.size().rows - 1);

    return {x, y + this->verticalScrollBar()->value()};
}

std::string x::ui::TerminalWidget::selectedText(void) const
{
    std::string text;

    if (!this->_selected) return text;
    const bool forward = this->_from.y() < this->_to.y() || (this->_from.y() == this->_to.y() && this->_from.x() <= this->_to.x());
    const QPoint first = forward ? this->_from : this->_to;
    const QPoint last = forward ? this->_to : this->_from;

    for (int y = first.y(); y <= last.y(); ++y) {
        const std::span<const x::term::Cell> row = this->row_(y);
        const int begin = y == first.y() ? first.x() : 0;
        const int end = std::min(y == last.y() ? last.x() + 1 : static_cast<int>(row.size()), static_cast<int>(row.size()));
        std::string line;

        for (int x = begin; x < end; ++x)
            x::term::append_cell(row[static_cast<std::size_t>(x)], line);
        line.erase(line.find_last_not_of(' ') + 1);
        if (y != first.y()) text += '\n';
        text += line;
    }
    return text;
}

void x::ui::TerminalWidget::copySelection(void)
{
    const std::string text = this->selectedText();
    QClipboard* clipboard = QGuiApplication::clipboard();

    if (text.empty()) return;
    clipboard->setText(QString::fromStdString(text));
    if (clipboard->supportsSelection()) clipboard->setText(QString::fromStdString(text), QClipboard::Selection);
}

void x::ui::TerminalWidget::paste(void)
{
    const std::string text = QGuiApplication::clipboard()->text().toStdString();

    if (text.empty() || this->_readOnly) return;
    const std::string bytes = x::term::encode_paste(text, this->_vt.modes());
    if (this->_typed) this->_typed({bytes, text, std::nullopt, true});
    this->send_(bytes);
}

void x::ui::TerminalWidget::clear(void)
{
    this->_vt.reset();
    this->_selected = false;
    this->_mark = -1;
    this->_overlay.clear();
    this->_overlayCursor.reset();
    this->refresh_();
}

void x::ui::TerminalWidget::reveal(const std::size_t row)
{
    this->refresh_(); // the range of the scroll bar is updated late after an output

    const std::size_t rows = this->_vt.history() + static_cast<std::size_t>(this->_vt.size().rows);
    if (rows == 0) return;
    this->_mark = static_cast<int>(std::min(row, rows - 1));
    this->verticalScrollBar()->setValue(this->_mark - this->_vt.size().rows / 2); // clamped by the bar
    this->viewport()->update();
}

void x::ui::TerminalWidget::setOverlay(std::vector<std::pair<x::term::Point, char32_t>> cells, const std::optional<x::term::Point> cursor)
{
    this->_overlay = std::move(cells);
    this->_overlayCursor = cursor;
    this->viewport()->update();
}
