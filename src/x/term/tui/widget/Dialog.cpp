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
##  @file Dialog.cpp

File Description:
##  Dialog with a message and its buttons
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/tui/widget/Dialog.hpp"
#include "x/term/tui/widget/frame.hpp"
#include "x/term/text/layout.hpp"
#include <algorithm>

static constexpr int MIN_WIDTH = 32;
static constexpr int MAX_WIDTH = 100;

x::term::Dialog::Dialog(const Kind kind, std::string title, std::vector<std::string> lines)
: _kind{kind}, _title{std::move(title)}, _lines{std::move(lines)}
{
    /* Nothing */
}

x::term::Dialog x::term::Dialog::text(std::string title, std::vector<std::string> lines)
{
    return Dialog(Kind::Text, std::move(title), std::move(lines));
}

x::term::Dialog x::term::Dialog::confirm(std::string title, std::vector<std::string> lines, std::string word)
{
    Dialog dialog(Kind::Confirm, std::move(title), std::move(lines));

    dialog._word = std::move(word);
    return dialog;
}

x::term::Dialog x::term::Dialog::input(std::string title, std::string_view initial, const bool masked)
{
    Dialog dialog(Kind::Input, std::move(title), {});

    dialog._field = x::term::TextField(initial, masked);
    return dialog;
}

x::term::Answer x::term::Dialog::handle(const x::term::Event& event)
{
    const x::term::Key* key = std::get_if<x::term::Key>(&event);
    const x::term::KeyCode code = key == nullptr ? x::term::KeyCode::None : key->code;

    if (code == x::term::KeyCode::Escape) return x::term::Answer::Cancelled;

    // A long text scrolls
    const x::term::Mouse* mouse = std::get_if<x::term::Mouse>(&event);
    const bool wheel = mouse != nullptr && mouse->action == x::term::MouseAction::Press;
    if (code == x::term::KeyCode::Up || (wheel && mouse->button == x::term::MouseButton::WheelUp)) {
        if (this->_scroll > 0) --this->_scroll;
    } else if (code == x::term::KeyCode::Down || (wheel && mouse->button == x::term::MouseButton::WheelDown))
        ++this->_scroll; // clamped by the next draw

    if (this->_kind == Kind::Text) return code == x::term::KeyCode::Enter ? x::term::Answer::Accepted : x::term::Answer::Open;
    if (this->_kind == Kind::Confirm && this->_word.empty()) {
        if (code != x::term::KeyCode::Char || key->ctrl || key->alt) return x::term::Answer::Open;
        if (key->ch == U'y' || key->ch == U'Y') return x::term::Answer::Accepted;
        if (key->ch == U'n' || key->ch == U'N') return x::term::Answer::Cancelled;
        return x::term::Answer::Open;
    }
    if (code != x::term::KeyCode::Enter) {
        this->_field.handle(event);
        return x::term::Answer::Open;
    }
    return this->_kind == Kind::Input || this->_field.text() == this->_word ? x::term::Answer::Accepted : x::term::Answer::Open;
}

std::optional<x::term::Point> x::term::Dialog::draw(x::term::Grid& grid, const x::term::Theme& theme, const x::design::Texts& texts)
{
    const x::term::Size size = grid.size();
    const bool field = this->_kind == Kind::Input || !this->_word.empty();
    std::vector<std::string> lines = this->_lines;
    std::vector<x::term::Hint> hints;

    if (!this->_word.empty()) lines.push_back(texts.get("action.confirm") + ": " + this->_word);
    if (this->_kind == Kind::Text) hints = {{"enter", texts.get("action.close"), {}}};
    else if (this->_kind == Kind::Input) hints = {{"enter", texts.get("action.ok"), {}}, {"esc", texts.get("action.cancel"), {}}};
    else if (this->_word.empty()) hints = {{"y", texts.get("action.yes"), {}}, {"n", texts.get("action.no"), {}}};
    else hints = {{"enter", texts.get("action.confirm"), {}}, {"esc", texts.get("action.cancel"), {}}};

    // As wide as its text, then as high as the wrapped lines
    int widest = x::term::text_width(this->_title) + 4;
    for (const std::string& line: lines)
        widest = std::max(widest, x::term::text_width(line));
    const int width = std::min(std::clamp(widest + 4, MIN_WIDTH, MAX_WIDTH), size.cols);

    std::vector<std::string> wrapped;
    for (const std::string& line: lines) {
        for (std::string& part: x::term::wrap_text(line, width - 4))
            wrapped.push_back(std::move(part));
    }
    const int fixed = 2 + 2 + (field ? 2 : 0); // borders, blank and hints, blank and field
    const int height = std::min(static_cast<int>(wrapped.size()) + fixed, size.rows);
    const x::term::Rect inside = x::term::draw_frame(grid, {(size.cols - width) / 2, (size.rows - height) / 2, width, height}, this->_title, theme);
    if (inside.empty()) return std::nullopt;

    const int body = std::max(height - fixed, 0);
    this->_scroll = std::min(this->_scroll, static_cast<std::size_t>(std::max(static_cast<int>(wrapped.size()) - body, 0)));
    for (int y = 0; y < body && this->_scroll + static_cast<std::size_t>(y) < wrapped.size(); ++y)
        grid.text(inside.x, inside.y + y, wrapped[this->_scroll + static_cast<std::size_t>(y)], theme.style(), inside.w);

    x::term::draw_hints(grid, {inside.x, inside.y + inside.h - 1, inside.w, 1}, hints, theme);
    if (!field) return std::nullopt;
    return this->_field.draw(grid, {inside.x, inside.y + std::max(inside.h - 3, 0), inside.w, 1}, theme);
}
