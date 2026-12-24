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
##  @file paint.cpp

File Description:
##  Drawing of the terminal widget and its size in cells
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/terminal/TerminalWidget.hpp"
#include "x/term/text/unicode.hpp"
#include "x/ui/theme/Theme.hpp"
#include <QScrollBar>
#include <functional>
#include <algorithm>
#include <QPainter>

// A color of a cell in the scheme shown; `fallback`: what the default color is here
static QColor ink(const x::term::Color color, const x::design::Color fallback)
{
    const x::design::Scheme scheme = x::ui::Theme::scheme();

    if (color.isDefault()) return x::ui::color(scheme, fallback);
    if (color.kind() == x::term::ColorKind::Rgb) return QColor::fromRgb(static_cast<QRgb>(color.value() | 0xFF000000));

    const x::design::Rgb value = x::design::terminal_color(scheme, static_cast<int>(color.value()));
    return QColor(value.r, value.g, value.b);
}

// Text and background colors of a cell of this style, attributes applied
static std::pair<QColor, QColor> colors_of(const x::term::Style& style)
{
    const bool bright = style.has(x::term::Attribute::Bold) && style.fg.kind() == x::term::ColorKind::Indexed && style.fg.value() < 8;
    QColor fg = ink(bright ? x::term::Color::indexed(static_cast<std::uint8_t>(style.fg.value() + 8)) : style.fg, x::design::Color::TerminalFg);
    QColor bg = ink(style.bg, x::design::Color::TerminalBg);

    if (style.has(x::term::Attribute::Inverse)) std::swap(fg, bg);
    if (style.has(x::term::Attribute::Hidden)) fg = bg;
    if (style.has(x::term::Attribute::Dim)) fg.setAlphaF(0.6F);
    return {fg, bg};
}

// The font of a cell of this style, from the one of the view
static QFont font_of(const QFont& base, const x::term::Style& style)
{
    QFont font = base;

    font.setBold(style.has(x::term::Attribute::Bold));
    font.setItalic(style.has(x::term::Attribute::Italic));
    font.setUnderline(style.has(x::term::Attribute::Underline));
    font.setStrikeOut(style.has(x::term::Attribute::Strike));
    return font;
}

/*
 * The text of the cells [from, to) of one style. A wide or combined character starts its own text: the grid
 * stays aligned. `origin`: the baseline of the first column of the row
*/
static void draw_text(QPainter& p, const std::span<const x::term::Cell> row, const int from, const int to, const int cols,
    const QPoint origin, const int cellWidth)
{
    const bool lined = p.font().underline() || p.font().strikeOut(); // drawn under spaces too
    std::string text;
    int start = from;
    const std::function<void(const int)> flush = [&](const int next) {
        if (text.find_first_not_of(' ') != std::string::npos || lined)
            p.drawText(origin.x() + start * cellWidth, origin.y(), QString::fromStdString(text));
        text.clear();
        start = next;
    };

    for (int i = from; i < to; ++i) {
        const x::term::Cell& cell = row[static_cast<std::size_t>(i)];
        const bool wide = i + 1 < cols && row[static_cast<std::size_t>(i + 1)].ch == 0;

        x::term::append_cell(cell, text);
        // ch 0: the right half of a wide one, nothing to draw there
        if (cell.ch == 0 || cell.ch >= 0x2E80 || wide) flush(i + 1);
    }
    (void)flush(to);
}

// A hollow one when the widget doesn't take the keys, else of the shape asked (DECSCUSR)
static void draw_cursor(QPainter& p, QRect cell, const int shape, const bool hollow)
{
    QColor color = x::ui::Theme::color(x::design::Color::Accent);

    if (hollow) {
        p.setPen(color);
        p.drawRect(cell.adjusted(0, 0, -1, -1));
        return;
    }
    if (shape >= 5) cell.setWidth(2); // bar
    else if (shape >= 3) cell.setTop(cell.bottom() - 2); // underline
    else color.setAlphaF(0.6F);
    p.fillRect(cell, color);
}

void x::ui::TerminalWidget::paintEvent(QPaintEvent* event)
{
    (void)event;
    QPainter p(this->viewport());
    const QColor background = x::ui::Theme::color(x::design::Color::TerminalBg);
    const int padding = x::design::metric::gap_s;
    const int top = this->verticalScrollBar()->value();
    const bool forward = this->_from.y() < this->_to.y() || (this->_from.y() == this->_to.y() && this->_from.x() <= this->_to.x());
    const QPoint first = forward ? this->_from : this->_to;
    const QPoint last = forward ? this->_to : this->_from;
    const std::function<bool(const int, const int)> selected = [&](const int x, const int y) {
        if (!this->_selected || y < first.y() || y > last.y()) return false;
        return (y != first.y() || x >= first.x()) && (y != last.y() || x <= last.x());
    };

    p.fillRect(this->viewport()->rect(), background);
    for (int y = 0; y < this->_vt.size().rows; ++y) {
        const std::span<const x::term::Cell> row = this->row_(top + y);
        const int cols = std::min(static_cast<int>(row.size()), this->_vt.size().cols);
        const int at = padding + y * this->_cellHeight;
        int x = 0;

        // Runs of cells of the same style: one fill and one text each
        while (x < cols) {
            const x::term::Style& style = row[static_cast<std::size_t>(x)].style;
            const bool sel = selected(x, top + y);
            int end = x + 1;
            while (end < cols && row[static_cast<std::size_t>(end)].style == style && selected(end, top + y) == sel)
                ++end;

            auto [fg, bg] = colors_of(style);

            if (sel) {
                bg = x::ui::Theme::color(x::design::Color::Accent);
                fg = x::ui::Theme::color(x::design::Color::AccentText);
            }

            const QRect area(padding + x * this->_cellWidth, at, (end - x) * this->_cellWidth, this->_cellHeight);
            if (bg != background) p.fillRect(area, bg);

            p.setFont(font_of(this->viewport()->font(), style));
            p.setPen(fg);
            draw_text(p, row, x, end, cols, QPoint(padding, at + this->_ascent), this->_cellWidth);
            x = end;
        }
    }

    // The row shown by reveal(): a tint over it
    if (this->_mark >= top && this->_mark < top + this->_vt.size().rows) {
        QColor tint = x::ui::Theme::color(x::design::Color::Accent);

        tint.setAlphaF(0.25F);
        p.fillRect(QRect(0, padding + (this->_mark - top) * this->_cellHeight, this->viewport()->width(), this->_cellHeight), tint);
    }

    // What is drawn over the screen and the cursor: on the live view only
    if (top != this->verticalScrollBar()->maximum()) return;
    this->paintOverlay_(p, padding);

    const x::term::Cursor& cursor = this->_vt.cursor();
    if (!cursor.visible) return;

    const x::term::Point point = this->_overlayCursor.value_or(cursor.at);
    if (point.x < 0 || point.y < 0 || point.x >= this->_vt.size().cols || point.y >= this->_vt.size().rows) return;

    const QRect cell(padding + point.x * this->_cellWidth, padding + point.y * this->_cellHeight, this->_cellWidth, this->_cellHeight);
    draw_cursor(p, cell, cursor.shape, !this->hasFocus() || this->_readOnly);
}

void x::ui::TerminalWidget::paintOverlay_(QPainter& p, const int padding) const
{
    const x::term::Size size = this->_vt.size();

    for (const auto &[point, ch]: this->_overlay) {
        const int width = x::term::char_width(ch);
        if (width < 1 || point.x < 0 || point.y < 0 || point.y >= size.rows || point.x + width > size.cols) continue;

        const std::span<const x::term::Cell> row = this->_vt.screen().row(point.y);
        if (static_cast<std::size_t>(point.x) >= row.size()) continue;

        const x::term::Style& style = row[static_cast<std::size_t>(point.x)].style;
        const auto [fg, bg] = colors_of(style);
        const QRect area(padding + point.x * this->_cellWidth, padding + point.y * this->_cellHeight, width * this->_cellWidth, this->_cellHeight);
        QFont font = this->viewport()->font();

        font.setBold(style.has(x::term::Attribute::Bold));
        font.setItalic(style.has(x::term::Attribute::Italic));
        p.fillRect(area, bg);
        p.setFont(font);
        p.setPen(fg);
        p.drawText(area.left(), area.top() + this->_ascent, QString::fromUcs4(&ch, 1));
        // Drawn by hand: a font may leave a space without its underline
        p.fillRect(QRect(area.left(), std::min(area.top() + this->_ascent + 1, area.bottom()), area.width(), 1), fg);
    }
}

void x::ui::TerminalWidget::resizeEvent(QResizeEvent* event)
{
    QAbstractScrollArea::resizeEvent(event);
    // A mirror keeps the size of the remote terminal
    if (this->_fixedSize) return this->refresh_();

    const x::term::Size size{
        std::max((this->viewport()->width() - 2 * x::design::metric::gap_s) / this->_cellWidth, 10),
        std::max((this->viewport()->height() - 2 * x::design::metric::gap_s) / this->_cellHeight, 4),
    };
    if (size != this->_vt.size()) {
        this->_vt.resize(size);
        if (this->_session) this->_session->resize(size);
        if (this->_resized) this->_resized(size);
    }
    this->refresh_();
}

void x::ui::TerminalWidget::focusInEvent(QFocusEvent* event)
{
    QAbstractScrollArea::focusInEvent(event);
    this->viewport()->update();
}

void x::ui::TerminalWidget::focusOutEvent(QFocusEvent* event)
{
    QAbstractScrollArea::focusOutEvent(event);
    this->viewport()->update();
}
