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
##  @file Vt.cpp

File Description:
##  Terminal emulation: cursor, scrolling, history
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/text/unicode.hpp"
#include "x/term/vt/Vt.hpp"
#include <algorithm>
#include <utility>

static x::term::Size clamped_(const x::term::Size size)
{
    return {std::clamp(size.cols, 1, 2000), std::clamp(size.rows, 1, 2000)};
}

x::term::Vt::Vt(const x::term::Size size, const std::size_t history)
: _screen{clamped_(size)}, _keep{history}, _bottom{clamped_(size).rows - 1}, _row_changes(static_cast<std::size_t>(clamped_(size).rows))
{
    /* Nothing */
}

void x::term::Vt::resize(const x::term::Size size)
{
    const x::term::Size next = clamped_(size);

    if (next == this->_screen.size()) return;

    // Rows lost at the bottom: the screen goes up so the cursor stays on it
    const int shift = std::max(0, this->_cursor.at.y - (next.rows - 1));
    if (shift > 0) {
        this->scroll_(0, this->_screen.size().rows - 1, shift);
        this->_cursor.at.y -= shift;
    }
    this->_screen.resize(next);
    if (this->_modes.alternate) this->_primary.resize(next);
    this->_top = 0;
    this->_bottom = next.rows - 1;
    this->_cursor.at = {std::min(this->_cursor.at.x, next.cols - 1), std::min(this->_cursor.at.y, next.rows - 1)};
    this->_saved_cursor.at = {std::min(this->_saved_cursor.at.x, next.cols - 1), std::min(this->_saved_cursor.at.y, next.rows - 1)};
    this->_wrap_pending = false;
    this->_row_changes.resize(static_cast<std::size_t>(next.rows));
    this->touch_(0, next.rows - 1);
}

void x::term::Vt::reset(void)
{
    this->restart_();
    this->_history.clear();
    this->_title.clear();
    this->_replies.clear();
}

void x::term::Vt::restart_(void)
{
    const x::term::Size size = this->_screen.size();

    this->_screen.clear();
    this->_primary = x::term::Grid{};
    this->_cursor = {};
    this->_saved_cursor = {};
    this->_pen = {};
    this->_saved_pen = {};
    this->_modes = {};
    this->_top = 0;
    this->_bottom = size.rows - 1;
    this->_wrap_pending = false;
    this->_insert = false;
    this->_last = 0;
    this->_partial.clear();
    this->touch_(0, size.rows - 1);
}

std::string x::term::Vt::text(void) const
{
    return this->_screen.plain();
}

std::string x::term::Vt::takeReplies(void)
{
    return std::exchange(this->_replies, {});
}

void x::term::Vt::print_(const char32_t ch)
{
    const int width = x::term::char_width(ch);
    const x::term::Size size = this->_screen.size();

    if (width == 0) { // joined to the character before: the last one written when the wrap waits
        this->_screen.put(this->_wrap_pending ? this->_cursor.at.x + 1 : this->_cursor.at.x, this->_cursor.at.y, ch, this->_pen);
        this->touch_(this->_cursor.at.y, this->_cursor.at.y);
        return;
    }
    if (width > size.cols) return;
    if (this->_wrap_pending && this->_modes.autowrap) {
        this->_cursor.at.x = 0;
        this->lineFeed_();
    }
    this->_wrap_pending = false;
    if (this->_cursor.at.x + width > size.cols) {
        if (this->_modes.autowrap) {
            this->_cursor.at.x = 0;
            this->lineFeed_();
        } else
            this->_cursor.at.x = size.cols - width;
    }
    if (this->_insert) this->_screen.insert(this->_cursor.at.x, this->_cursor.at.y, width, this->blank_());
    this->_screen.put(this->_cursor.at.x, this->_cursor.at.y, ch, this->_pen);
    this->_last = ch;
    this->touch_(this->_cursor.at.y, this->_cursor.at.y);

    // The cursor stays on the last column: the wrap happens with the next character
    if (this->_cursor.at.x + width >= size.cols) {
        this->_cursor.at.x = size.cols - 1;
        this->_wrap_pending = this->_modes.autowrap;
    } else
        this->_cursor.at.x += width;
}

void x::term::Vt::lineFeed_(void)
{
    this->_wrap_pending = false;
    if (this->_cursor.at.y == this->_bottom) this->scroll_(this->_top, this->_bottom, 1);
    else if (this->_cursor.at.y < this->_screen.size().rows - 1) ++this->_cursor.at.y;
    ++this->_changes;
}

void x::term::Vt::reverseFeed_(void)
{
    this->_wrap_pending = false;
    if (this->_cursor.at.y == this->_top) this->scroll_(this->_top, this->_bottom, -1);
    else if (this->_cursor.at.y > 0) --this->_cursor.at.y;
    ++this->_changes;
}

void x::term::Vt::move_(const int x, const int y)
{
    const x::term::Size size = this->_screen.size();

    this->_cursor.at = {std::clamp(x, 0, size.cols - 1), std::clamp(y, 0, size.rows - 1)};
    this->_wrap_pending = false;
    ++this->_changes;
}

void x::term::Vt::scroll_(const int top, const int bottom, const int count)
{
    // Lines leaving the top of the main screen go to the history
    if (count > 0 && top == 0 && !this->_modes.alternate && this->_keep > 0) {
        for (int y = 0; y < std::min(count, bottom + 1); ++y) {
            const std::span<const x::term::Cell> row = this->_screen.row(y);
            this->_history.emplace_back(row.begin(), row.end());
        }
        while (this->_history.size() > this->_keep)
            this->_history.pop_front();
    }
    this->_screen.scroll(top, bottom, count, this->blank_());
    this->touch_(top, bottom);
}

void x::term::Vt::erase_(const int from_x, const int from_y, const int to_x, const int to_y)
{
    const int last = this->_screen.size().cols - 1;

    for (int y = std::max(from_y, 0); y <= std::min(to_y, this->_screen.size().rows - 1); ++y) {
        const int first = y == from_y ? from_x : 0;
        const int end = y == to_y ? to_x : last;

        this->_screen.fill({first, y, end - first + 1, 1}, this->blank_());
    }
    this->_wrap_pending = false;
    this->touch_(from_y, to_y);
}

void x::term::Vt::alternate_(const bool enabled)
{
    if (enabled == this->_modes.alternate) return;
    const x::term::Size size = this->_screen.size();

    if (enabled) {
        this->_primary = std::move(this->_screen);
        this->_screen = x::term::Grid{size};
    } else {
        this->_screen = std::move(this->_primary);
        this->_screen.resize(size);
        this->_primary = x::term::Grid{};
    }
    this->_modes.alternate = enabled;
    this->_top = 0;
    this->_bottom = size.rows - 1;
    this->_wrap_pending = false;
    this->touch_(0, size.rows - 1);
}

void x::term::Vt::touch_(const int from, const int to)
{
    ++this->_changes;
    for (int y = std::max(from, 0); y <= std::min(to, static_cast<int>(this->_row_changes.size()) - 1); ++y)
        this->_row_changes[static_cast<std::size_t>(y)] = this->_changes;
}
