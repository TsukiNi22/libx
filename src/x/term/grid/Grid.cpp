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
##  @file Grid.cpp

File Description:
##  Screen of cells and what is drawn on it
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/text/unicode.hpp"
#include "x/term/grid/Grid.hpp"
#include <algorithm>
#include <cstdlib>

void x::term::append_cell(const x::term::Cell& cell, std::string& out)
{
    if (cell.ch == 0) return;
    x::term::encode_utf8(cell.ch, out);
    for (const char32_t mark: cell.marks) {
        if (mark == 0) return;
        x::term::encode_utf8(mark, out);
    }
}

void x::term::Grid::resize(const x::term::Size size)
{
    const x::term::Size next{std::max(size.cols, 0), std::max(size.rows, 0)};

    if (next == this->_size) return;
    std::vector<x::term::Cell> cells(static_cast<std::size_t>(next.cols) * static_cast<std::size_t>(next.rows));
    const int cols = std::min(next.cols, this->_size.cols);

    for (int y = 0; y < std::min(next.rows, this->_size.rows); ++y)
        std::copy_n(this->_cells.begin() + static_cast<std::ptrdiff_t>(this->index_(0, y)), cols,
            cells.begin() + static_cast<std::ptrdiff_t>(y) * next.cols);
    this->_cells = std::move(cells);
    this->_size = next;
    for (int y = 0; y < next.rows; ++y)
        this->repair_(y);
}

void x::term::Grid::clear(const x::term::Style& style)
{
    std::fill(this->_cells.begin(), this->_cells.end(), x::term::Cell{U' ', {}, style});
}

void x::term::Grid::put(const int x, const int y, const char32_t ch, const x::term::Style& style)
{
    const int width = x::term::char_width(ch);

    if (width == 0) {
        // A combining mark joins the character before x (x may be one past the end of the row)
        if (ch < 0x300 || x <= 0 || x > this->_size.cols || y < 0 || y >= this->_size.rows) return;
        const int base = x > 1 && this->_cells[this->index_(x - 1, y)].ch == 0 ? x - 2 : x - 1;

        for (char32_t& mark: this->_cells[this->index_(base, y)].marks) {
            if (mark != 0) continue;
            mark = ch;
            break;
        }
        return;
    }
    if (!this->inside_(x, y)) return;

    // A wide character partly overwritten disappears whole
    if (x > 0 && this->_cells[this->index_(x, y)].ch == 0) this->_cells[this->index_(x - 1, y)].ch = U' ';
    const int end = std::min(x + width, this->_size.cols);
    if (end < this->_size.cols && this->_cells[this->index_(end, y)].ch == 0) this->_cells[this->index_(end, y)].ch = U' ';

    if (x + width > this->_size.cols) {
        this->_cells[this->index_(x, y)] = {U' ', {}, style};
        return;
    }
    this->_cells[this->index_(x, y)] = {ch, {}, style};
    if (width == 2) this->_cells[this->index_(x + 1, y)] = {0, {}, style};
}

int x::term::Grid::text(const int x, const int y, std::string_view utf8, const x::term::Style& style, const int max)
{
    const int limit = max < 0 ? this->_size.cols : std::min(this->_size.cols, x + max);
    std::size_t pos = 0;
    int column = x;

    while (pos < utf8.size()) {
        const char32_t ch = x::term::decode_utf8(utf8, pos);
        const int width = x::term::char_width(ch);

        if (width == 0) {
            if (column > x) this->put(column, y, ch, style);
            continue;
        }
        if (column + width > limit) break;
        this->put(column, y, ch, style);
        column += width;
    }
    return column;
}

void x::term::Grid::fill(const x::term::Rect& area, const x::term::Style& style, const char32_t ch)
{
    const int step = std::max(1, x::term::char_width(ch));
    const int right = std::min(area.x + area.w, this->_size.cols);
    const int bottom = std::min(area.y + area.h, this->_size.rows);

    for (int y = std::max(area.y, 0); y < bottom; ++y) {
        for (int x = std::max(area.x, 0); x + step <= right; x += step)
            this->put(x, y, ch, style);
    }
}

void x::term::Grid::restyle(const x::term::Rect& area, const x::term::Style& style)
{
    const int right = std::min(area.x + area.w, this->_size.cols);
    const int bottom = std::min(area.y + area.h, this->_size.rows);

    for (int y = std::max(area.y, 0); y < bottom; ++y) {
        for (int x = std::max(area.x, 0); x < right; ++x)
            this->_cells[this->index_(x, y)].style = style;
    }
}

void x::term::Grid::scroll(const int top, const int bottom, const int count, const x::term::Style& blank)
{
    const int first = std::max(top, 0);
    const int last = std::min(bottom, this->_size.rows - 1);

    if (first > last || count == 0) return;
    const int height = last - first + 1;
    const int moved = std::min(std::abs(count), height);
    const auto begin = this->_cells.begin() + static_cast<std::ptrdiff_t>(this->index_(0, first));
    const std::vector<x::term::Cell>::iterator end = begin + static_cast<std::ptrdiff_t>(height) * this->_size.cols;
    const std::ptrdiff_t shift = static_cast<std::ptrdiff_t>(moved) * this->_size.cols;

    if (count > 0) {
        std::move(begin + shift, end, begin);
        std::fill(end - shift, end, x::term::Cell{U' ', {}, blank});
    } else {
        std::move_backward(begin, end - shift, end);
        std::fill(begin, begin + shift, x::term::Cell{U' ', {}, blank});
    }
}

void x::term::Grid::insert(const int x, const int y, const int count, const x::term::Style& blank)
{
    if (!this->inside_(x, y) || count <= 0) return;
    const int added = std::min(count, this->_size.cols - x);
    const auto begin = this->_cells.begin() + static_cast<std::ptrdiff_t>(this->index_(x, y));
    const std::vector<x::term::Cell>::iterator end = begin + (this->_size.cols - x);

    std::move_backward(begin, end - added, end);
    std::fill(begin, begin + added, x::term::Cell{U' ', {}, blank});
    this->repair_(y);
}

void x::term::Grid::erase(const int x, const int y, const int count, const x::term::Style& blank)
{
    if (!this->inside_(x, y) || count <= 0) return;
    const int removed = std::min(count, this->_size.cols - x);
    const auto begin = this->_cells.begin() + static_cast<std::ptrdiff_t>(this->index_(x, y));
    const std::vector<x::term::Cell>::iterator end = begin + (this->_size.cols - x);

    std::move(begin + removed, end, begin);
    std::fill(end - removed, end, x::term::Cell{U' ', {}, blank});
    this->repair_(y);
}

std::string x::term::Grid::line(const int y) const
{
    std::string out;

    for (const x::term::Cell& cell: this->row(y))
        x::term::append_cell(cell, out);
    while (!out.empty() && out.back() == ' ')
        out.pop_back();
    return out;
}

std::string x::term::Grid::plain(void) const
{
    std::string out;

    for (int y = 0; y < this->_size.rows; ++y)
        out += this->line(y) + "\n";
    return out;
}

void x::term::Grid::repair_(const int y)
{
    for (int x = 0; x < this->_size.cols; ++x) {
        x::term::Cell& cell = this->_cells[this->index_(x, y)];

        if (cell.ch == 0) {
            if (x == 0 || x::term::char_width(this->_cells[this->index_(x - 1, y)].ch) != 2) cell.ch = U' ';
        } else if (x::term::char_width(cell.ch) == 2 && (x + 1 >= this->_size.cols || this->_cells[this->index_(x + 1, y)].ch != 0))
            cell.ch = U' ';
    }
}
