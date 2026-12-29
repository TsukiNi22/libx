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
##  @file TextField.cpp

File Description:
##  One line text field
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/tui/widget/TextField.hpp"
#include "x/term/text/unicode.hpp"
#include <functional>
#include <algorithm>

static constexpr char32_t BULLET = U'•';

// A secret typed in a masked field: written over before the memory is given back
static void wipe_(std::u32string& text)
{
    volatile char32_t* data = text.data();

    for (std::size_t i = 0; i < text.size(); ++i)
        data[i] = 0;
    text.clear();
}

x::term::TextField::TextField(std::string_view initial, const bool masked)
: _masked{masked}
{
    this->_text.reserve(64); // most secrets then never move
    this->set(initial);
}

x::term::TextField::~TextField()
{
    if (this->_masked) wipe_(this->_text);
}

void x::term::TextField::set(std::string_view text)
{
    std::size_t pos = 0;

    wipe_(this->_text);
    this->_cursor = 0;
    this->_first = 0;
    this->_cut = false;
    while (pos < text.size())
        this->insert_(x::term::decode_utf8(text, pos));
}

void x::term::TextField::insert_(const char32_t ch)
{
    // One line: no control character
    if (ch < 0x20 || (ch >= 0x7F && ch < 0xA0)) return;
    if (this->_text.size() >= TextField::LIMIT) {
        this->_cut = true;
        return;
    }
    this->_text.insert(this->_cursor, 1, ch);
    ++this->_cursor;
}

void x::term::TextField::erase_(const std::size_t from, const std::size_t to)
{
    this->_text.erase(from, to - from);
    this->_cursor = from;
    this->_cut = false;
}

bool x::term::TextField::handle(const x::term::Event& event)
{
    if (const x::term::Paste* paste = std::get_if<x::term::Paste>(&event)) {
        std::size_t pos = 0;

        while (pos < paste->text.size())
            this->insert_(x::term::decode_utf8(paste->text, pos));
        this->_cut = this->_cut || paste->cut;
        return true;
    }
    const x::term::Key* key = std::get_if<x::term::Key>(&event);
    if (key == nullptr || key->alt) return false;

    if (key->ctrl) {
        if (key->code != x::term::KeyCode::Char) return false;
        switch (key->ch) {
            case U'a': this->_cursor = 0; break;
            case U'e': this->_cursor = this->_text.size(); break;
            case U'u': this->erase_(0, this->_cursor); break;
            case U'k': this->erase_(this->_cursor, this->_text.size()); break;
            case U'w': { // the word before the cursor
                std::size_t from = this->_cursor;

                while (from > 0 && this->_text[from - 1] == U' ')
                    --from;
                while (from > 0 && this->_text[from - 1] != U' ')
                    --from;
                this->erase_(from, this->_cursor);
                break;
            }
            default: return false;
        }
        return true;
    }

    switch (key->code) {
        case x::term::KeyCode::Char: this->insert_(key->ch); break;
        case x::term::KeyCode::Backspace:
            if (this->_cursor > 0) this->erase_(this->_cursor - 1, this->_cursor);
            break;
        case x::term::KeyCode::Delete:
            if (this->_cursor < this->_text.size()) this->erase_(this->_cursor, this->_cursor + 1);
            break;
        case x::term::KeyCode::Left:
            if (this->_cursor > 0) --this->_cursor;
            break;
        case x::term::KeyCode::Right:
            if (this->_cursor < this->_text.size()) ++this->_cursor;
            break;
        case x::term::KeyCode::Home: this->_cursor = 0; break;
        case x::term::KeyCode::End:  this->_cursor = this->_text.size(); break;
        default: return false;
    }
    return true;
}

x::term::Point x::term::TextField::draw(x::term::Grid& grid, const x::term::Rect& area, const x::term::Theme& theme)
{
    const x::term::Style style{theme.text, theme.surface, 0};
    const std::function<int(const std::size_t, const std::size_t)> width = [this](const std::size_t from, const std::size_t to) {
        int total = 0;

        for (std::size_t i = from; i < to; ++i)
            total += this->_masked ? 1 : x::term::char_width(this->_text[i]);
        return total;
    };

    if (area.empty()) return {area.x, area.y};
    grid.fill({area.x, area.y, area.w, 1}, style, U' ');

    // The last column says that something was dropped
    const int room = this->_cut && area.w > 1 ? area.w - 1 : area.w;
    if (room < area.w) grid.put(area.x + room, area.y, U'!', {theme.warn, theme.surface, 0});

    // The cursor stays in sight, no room lost after an erase
    this->_first = std::min(this->_first, this->_cursor);
    while (this->_first < this->_cursor && width(this->_first, this->_cursor) >= room)
        ++this->_first;
    while (this->_first > 0 && width(this->_first - 1, this->_text.size()) < room)
        --this->_first;

    int x = area.x;
    for (std::size_t i = this->_first; i < this->_text.size(); ++i) {
        const int step = width(i, i + 1);

        if (x + step > area.x + room) break;
        grid.put(x, area.y, this->_masked ? BULLET : this->_text[i], style);
        x += step;
    }
    return {std::min(area.x + width(this->_first, this->_cursor), area.x + room - 1), area.y};
}
