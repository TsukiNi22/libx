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
##  @file List.cpp

File Description:
##  List with a selection and a scroll
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/tui/widget/List.hpp"
#include "x/term/text/layout.hpp"
#include <algorithm>

void x::term::List::resize(const std::size_t count)
{
    this->_count = count;
    this->select(this->_selected);
    this->_top = std::min(this->_top, this->_selected);
}

void x::term::List::select(const std::size_t index)
{
    this->_selected = this->_count == 0 ? 0 : std::min(index, this->_count - 1);
}

void x::term::List::move(const long long delta)
{
    if (this->_count == 0) return;
    const long long target = static_cast<long long>(this->_selected) + delta;

    this->select(static_cast<std::size_t>(std::max(target, 0LL)));
}

bool x::term::List::handle(const x::term::Event& event)
{
    const long long page = std::max(this->_area.h - 1, 1);

    if (const x::term::Mouse* mouse = std::get_if<x::term::Mouse>(&event)) {
        if (mouse->action != x::term::MouseAction::Press || !this->_area.contains(mouse->at)) return false;
        if (mouse->button == x::term::MouseButton::WheelUp) this->move(-1);
        else if (mouse->button == x::term::MouseButton::WheelDown) this->move(1);
        else if (mouse->button == x::term::MouseButton::Left) {
            const std::size_t index = this->_top + static_cast<std::size_t>(mouse->at.y - this->_area.y);

            if (index >= this->_count) return false;
            this->select(index);
        } else
            return false;
        return true;
    }

    const x::term::Key* key = std::get_if<x::term::Key>(&event);
    if (key == nullptr || key->ctrl || key->alt || key->shift) return false;
    switch (key->code) {
        case x::term::KeyCode::Up:       this->move(-1);    break;
        case x::term::KeyCode::Down:     this->move(1);     break;
        case x::term::KeyCode::PageUp:   this->move(-page); break;
        case x::term::KeyCode::PageDown: this->move(page);  break;
        case x::term::KeyCode::Home:     this->select(0);   break;
        case x::term::KeyCode::End:      this->select(this->_count); break;
        default: return false;
    }
    return true;
}

void x::term::List::draw(x::term::Grid& grid, const x::term::Rect& area, const std::function<x::term::ListRow(std::size_t)>& row, const x::term::Theme& theme)
{
    this->_area = area;
    if (area.empty()) return;
    const std::size_t height = static_cast<std::size_t>(area.h);

    // The selection stays in sight, no blank row at the end of a long list
    if (this->_selected < this->_top) this->_top = this->_selected;
    else if (this->_selected >= this->_top + height) this->_top = this->_selected - height + 1;
    this->_top = std::min(this->_top, this->_count > height ? this->_count - height : 0);

    for (std::size_t i = 0; i < height && this->_top + i < this->_count; ++i) {
        const std::size_t index = this->_top + i;
        const x::term::ListRow item = row(index);
        const bool selected = index == this->_selected;
        const x::term::Style style = selected ? theme.selected() : theme.style(item.tone);
        const int y = area.y + static_cast<int>(i);
        const int right = std::min(x::term::text_width(item.right), area.w / 2);
        const int left = std::max(area.w - right - (right > 0 ? 1 : 0), 0);

        grid.fill({area.x, y, area.w, 1}, style, U' ');
        grid.text(area.x, y, x::term::fit_text(item.left, left), style);
        if (right > 0) grid.text(area.x + area.w - right, y, x::term::fit_text(item.right, right), selected ? style : theme.style(x::term::Tone::Muted));
    }
}
