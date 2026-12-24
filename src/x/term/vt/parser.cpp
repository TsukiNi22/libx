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
##  @file parser.cpp

File Description:
##  Escape sequences read by the terminal emulation
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/text/unicode.hpp"
#include "x/term/vt/Vt.hpp"
#include <algorithm>
#include <optional>
#include <utility>

static constexpr char ESC = '\x1b';
static constexpr std::size_t SEQUENCE_LIMIT = 65536; // a sequence never ended is dropped
static constexpr std::size_t TITLE_LIMIT = 1024;

// Numbers separated by ';' or ':', -1 for an empty one
static std::vector<int> numbers_(std::string_view body)
{
    std::vector<int> out;
    int value = -1;

    for (const char c: body) {
        if (c >= '0' && c <= '9') value = std::min((value < 0 ? 0 : value) * 10 + (c - '0'), 1000000);
        else if (c == ';' || c == ':') {out.push_back(value); value = -1;}
    }
    if (!body.empty()) out.push_back(value);
    return out;
}

static int param_(const std::vector<int>& params, const std::size_t index, const int fallback)
{
    return index < params.size() && params[index] > 0 ? params[index] : fallback;
}

// Where a sequence moving the cursor goes, nothing for another one. `top`, `bottom`: the scrolled region
static std::optional<x::term::Point> target_(const char final, const std::vector<int>& params, const x::term::Point at,
    const int count, const int rows, const int top, const int bottom)
{
    switch (final) {
        case 'A': return x::term::Point{at.x, std::max(at.y - count, at.y >= top ? top : 0)};
        case 'B': case 'e': return x::term::Point{at.x, std::min(at.y + count, at.y <= bottom ? bottom : rows - 1)};
        case 'C': case 'a': return x::term::Point{at.x + count, at.y};
        case 'D': return x::term::Point{at.x - count, at.y};
        case 'E': return x::term::Point{0, at.y + count};
        case 'F': return x::term::Point{0, at.y - count};
        case 'G': case '`': return x::term::Point{param_(params, 0, 1) - 1, at.y};
        case 'd': return x::term::Point{at.x, param_(params, 0, 1) - 1};
        case 'H': case 'f': return x::term::Point{param_(params, 1, 1) - 1, param_(params, 0, 1) - 1};
        default: return std::nullopt;
    }
}

// What J (screen) and K (line) erase: first and last cell
static std::optional<std::pair<x::term::Point, x::term::Point>> erased_(const char final, const int mode,
    const x::term::Point at, const x::term::Size size)
{
    const x::term::Point end = {size.cols - 1, size.rows - 1};
    const bool line = final == 'K';

    if (final != 'J' && !line) return std::nullopt;
    switch (mode) {
        case 0: return std::pair{at, line ? x::term::Point{end.x, at.y} : end};
        case 1: return std::pair{x::term::Point{0, line ? at.y : 0}, at};
        case 2: return std::pair{x::term::Point{0, line ? at.y : 0}, line ? x::term::Point{end.x, at.y} : end};
        default: return std::nullopt;
    }
}

// Answer of the terminal to a request, "": none
static std::string report_(const char marker, const char final, const std::vector<int>& params, const x::term::Point at)
{
    const int first = param_(params, 0, 0);

    if (marker == '>') return final == 'c' ? "\x1b[>0;0;0c" : "";
    if (marker != '\0' && marker != '?') return "";
    if (final == 'n' && first == 6) // where the cursor is
        return (marker == '?' ? "\x1b[?" : "\x1b[") + std::to_string(at.y + 1) + ";" + std::to_string(at.x + 1) + "R";
    if (marker != '\0') return "";
    if (final == 'n' && first == 5) return "\x1b[0n";
    if (final == 'c' && first == 0) return "\x1b[?62;22c";
    return "";
}

void x::term::Vt::feed(std::string_view bytes)
{
    for (const char byte: bytes)
        this->byte_(byte);
}

void x::term::Vt::byte_(const char byte)
{
    const unsigned char c = static_cast<unsigned char>(byte);

    if (!this->_sequence.empty()) {
        this->escape_(byte);
        return;
    }
    // UTF-8: the bytes of a character gathered, a broken one shown as U+FFFD
    if (!this->_partial.empty() && (c & 0xC0U) != 0x80U) {
        this->_partial.clear();
        this->print_(0xFFFD);
    }
    if (c < 0x20 || c == 0x7F) {
        if (byte == ESC) this->_sequence = byte;
        else this->control_(byte);
        return;
    }
    if (c < 0x80) {
        this->print_(c);
        return;
    }
    this->_partial += byte;
    if (this->_partial.size() < x::term::utf8_length(this->_partial.front())) return;
    std::size_t pos = 0;
    const char32_t ch = x::term::decode_utf8(this->_partial, pos);
    this->_partial.clear();
    this->print_(ch);
}

void x::term::Vt::control_(const char byte)
{
    switch (byte) {
        case '\b': this->move_(this->_cursor.at.x - 1, this->_cursor.at.y); break;
        case '\t': this->move_((this->_cursor.at.x / 8 + 1) * 8, this->_cursor.at.y); break;
        case '\r': this->move_(0, this->_cursor.at.y); break;
        case '\n': case '\v': case '\f': this->lineFeed_(); break;
        default: break;
    }
}

void x::term::Vt::escape_(const char byte)
{
    const unsigned char c = static_cast<unsigned char>(byte);
    const char kind = this->_sequence.size() > 1 ? this->_sequence[1] : '\0';
    const bool string = kind == ']' || kind == 'P' || kind == '_' || kind == '^'; // OSC, DCS, APC, PM

    if (byte == '\x18' || byte == '\x1a') { // CAN, SUB: cancelled
        this->_sequence.clear();
        return;
    }
    if (byte == ESC && !string) { // a new one starts
        this->_sequence = byte;
        return;
    }
    this->_sequence += byte;
    if (this->_sequence.size() > SEQUENCE_LIMIT) {
        this->_sequence.clear();
        return;
    }
    if (this->_sequence.size() == 2) {
        if (std::string_view("[]P_^()*+#% ").find(byte) != std::string_view::npos) return; // more to come
        this->_sequence.clear();
        this->single_(byte);
        return;
    }
    if (kind == '[') { // CSI: until a final byte, the controls inside executed
        if (c < 0x20) {
            this->_sequence.pop_back();
            this->control_(byte);
        } else if (c >= 0x40 && c <= 0x7E) {
            const std::string sequence = std::exchange(this->_sequence, {});
            this->csi_(std::string_view(sequence).substr(2, sequence.size() - 3), byte);
        }
    } else if (string) { // until BEL or ESC backslash
        const bool terminated = byte == '\\' && this->_sequence[this->_sequence.size() - 2] == ESC;

        if (byte != '\x07' && !terminated) return;
        const std::string sequence = std::exchange(this->_sequence, {});
        if (kind == ']') this->osc_(std::string_view(sequence).substr(2, sequence.size() - (terminated ? 4 : 3)));
    } else
        this->_sequence.clear(); // charset and the like: one byte
}

void x::term::Vt::single_(const char kind)
{
    switch (kind) {
        case '7':
            this->_savedCursor = this->_cursor;
            this->_savedPen = this->_pen;
            break;
        case '8':
            this->_pen = this->_savedPen;
            this->move_(this->_savedCursor.at.x, this->_savedCursor.at.y);
            break;
        case 'D': this->lineFeed_(); break;
        case 'E':
            this->_cursor.at.x = 0;
            this->lineFeed_();
            break;
        case 'M': this->reverseFeed_(); break;
        case 'c': this->restart_(); break;
        default: break; // keypad modes: nothing drawn
    }
}

void x::term::Vt::csi_(std::string_view body, const char final)
{
    const char marker = !body.empty() && body.front() >= '<' && body.front() <= '?' ? body.front() : '\0';
    if (marker != '\0') body.remove_prefix(1);
    const std::size_t end = body.find_last_not_of(" !\"#$%&'()*+,-./");
    const std::string_view intermediate = body.substr(end == std::string_view::npos ? 0 : end + 1);
    body.remove_suffix(intermediate.size());
    const std::vector<int> params = numbers_(body);
    const x::term::Size size = this->_screen.size();
    const x::term::Point at = this->_cursor.at;
    const int count = std::min(param_(params, 0, 1), std::max(size.cols, size.rows)); // never more than the screen

    // Private markers and intermediate bytes make other commands: never read as the plain ones
    if (!intermediate.empty()) {
        if (intermediate == " " && final == 'q') {
            this->_cursor.shape = std::clamp(param_(params, 0, 0), 0, 6);
            ++this->_changes;
        } else if (intermediate == "!" && final == 'p') { // soft reset
            this->_modes.application_cursor = false;
            this->_modes.autowrap = true;
            this->_cursor.visible = true;
            this->_insert = false;
            this->_pen = {};
            this->_top = 0;
            this->_bottom = size.rows - 1;
        }
        return;
    }
    this->_replies += report_(marker, final, params, at);
    if (marker == '?' && (final == 'h' || final == 'l')) this->privateModes_(params, final == 'h');
    if (marker != '\0') return;

    if (const std::optional<x::term::Point> to = target_(final, params, at, count, size.rows, this->_top, this->_bottom)) {
        this->move_(to->x, to->y);
        return;
    }
    if (const std::optional<std::pair<x::term::Point, x::term::Point>> area = erased_(final, param_(params, 0, 0), at, size)) {
        this->erase_(area->first.x, area->first.y, area->second.x, area->second.y);
        return;
    }

    switch (final) {
        case 'J': // the other modes of J erase an area
            if (param_(params, 0, 0) == 3) {this->_history.clear(); ++this->_changes;}
            break;
        case 'X': this->erase_(at.x, at.y, std::min(at.x + count, size.cols) - 1, at.y); break;
        case 'P': case '@':
            if (final == 'P') this->_screen.erase(at.x, at.y, count, this->blank_());
            else this->_screen.insert(at.x, at.y, count, this->blank_());
            this->touch_(at.y, at.y);
            break;
        case 'L': case 'M':
            if (at.y < this->_top || at.y > this->_bottom) break;
            this->_screen.scroll(at.y, this->_bottom, final == 'M' ? count : -count, this->blank_());
            this->touch_(at.y, this->_bottom);
            this->move_(0, at.y);
            break;
        case 'S': this->scroll_(this->_top, this->_bottom, count); break;
        case 'T': this->scroll_(this->_top, this->_bottom, -count); break;
        case 'b': // the last character repeated
            for (int i = 0; this->_last != 0 && i < std::min(param_(params, 0, 1), size.cols * size.rows); ++i)
                this->print_(this->_last);
            break;
        case 'r': {
            const int top = param_(params, 0, 1) - 1;
            const int bottom = std::min(param_(params, 1, size.rows), size.rows) - 1;

            if (top >= bottom) break;
            this->_top = top;
            this->_bottom = bottom;
            this->move_(0, 0);
            break;
        }
        case 'h': case 'l':
            if (std::find(params.begin(), params.end(), 4) != params.end()) this->_insert = final == 'h';
            break;
        case 's':
            if (params.empty()) this->single_('7');
            break;
        case 'u': this->single_('8'); break;
        case 'm': this->sgr_(body); break;
        default: break; // window operations, tab stops: ignored
    }
}

void x::term::Vt::privateModes_(const std::vector<int>& params, const bool enabled)
{
    for (const int mode: params) {
        switch (mode) {
            case 1:    this->_modes.application_cursor = enabled; break;
            case 7:    this->_modes.autowrap = enabled; break;
            case 25:   this->_cursor.visible = enabled; break;
            case 47:
            case 1047: this->alternate_(enabled); break;
            case 1000: this->_modes.mouse_click = enabled; break;
            case 1002: this->_modes.mouse_drag = enabled; break;
            case 1003: this->_modes.mouse_motion = enabled; break;
            case 1004: this->_modes.focus_events = enabled; break;
            case 1006: this->_modes.mouse_sgr = enabled; break;
            case 1048: this->single_(enabled ? '7' : '8'); break;
            case 1049: // the cursor saved, the alternate screen blank
                if (enabled == this->_modes.alternate) break;
                if (enabled) this->single_('7');
                this->alternate_(enabled);
                if (!enabled) this->single_('8');
                break;
            case 2004: this->_modes.bracketed_paste = enabled; break;
            case 2026: this->_modes.synchronizing = enabled; break;
            default: break;
        }
    }
    ++this->_changes;
}

void x::term::Vt::osc_(std::string_view body)
{
    if (body.size() < 2 || (body[0] != '0' && body[0] != '2') || body[1] != ';') return;
    this->_title = body.substr(2, TITLE_LIMIT);
    ++this->_changes;
}
