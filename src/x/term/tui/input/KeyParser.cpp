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
##  @file KeyParser.cpp

File Description:
##  Bytes of a terminal turned into events
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/tui/input/KeyParser.hpp"
#include "x/term/text/unicode.hpp"
#include <algorithm>
#include <optional>
#include <array>

static constexpr std::string_view PASTE_START = "\x1b[200~";
static constexpr std::string_view PASTE_END = "\x1b[201~";
static constexpr char ESC = '\x1b';

// A typed secret may be there: written over before the memory is given back
static void wipe_(std::string& text)
{
    volatile char* data = text.data();

    for (std::size_t i = 0; i < text.size(); ++i)
        data[i] = 0;
    text.clear();
}

static x::term::Event key_event_(const x::term::KeyCode code, const bool alt = false)
{
    x::term::Key key;

    key.code = code;
    key.alt = alt;
    return key;
}

static x::term::Event char_event_(const char32_t ch, const bool ctrl, const bool alt)
{
    return x::term::Key{x::term::KeyCode::Char, ch, 0, ctrl, alt, false};
}

// "ESC ]", "ESC P" and "ESC _" are Alt keys too: the next byte tells an answer of the terminal
static bool reply_(const char kind, const char next)
{
    const bool digit = next >= '0' && next <= '9';

    if (kind == ']') return digit || next == 'l' || next == 'L'; // colour, clipboard, title
    if (kind == 'P') return digit || next == '>' || next == '!'; // settings, version, identifier
    return kind == '_' && next == 'G'; // graphics
}

// Bytes of a string answer ended by BEL or "ESC \", 0: more needed, nullopt: it was being typed
static std::optional<std::size_t> string_(std::string_view bytes)
{
    for (std::size_t i = 2; i < bytes.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(bytes[i]);
        if (c == '\a') return i + 1;
        if (c == ESC) {
            if (i + 1 == bytes.size()) return 0;
            if (bytes[i + 1] == '\\') return i + 2;
            return std::nullopt;
        }
        if (c < 0x20 || c == 0x7F) return std::nullopt; // Enter, Ctrl+C
    }
    return 0;
}

// "row ; column"
static bool position_(std::string_view body)
{
    return body.find(';') != std::string_view::npos && body.find_first_not_of("0123456789;") == std::string_view::npos;
}

// xterm: 1 + shift + 2 alt + 4 ctrl
static void modifiers_(x::term::Key& key, const int parameter)
{
    const int bits = std::max(parameter - 1, 0);

    key.shift = key.shift || (bits & 1) != 0;
    key.alt = key.alt || (bits & 2) != 0;
    key.ctrl = key.ctrl || (bits & 4) != 0;
}

// The key of a code of "CSI code ; mod u" and "CSI 27 ; mod ; code ~"
static void code_key_(x::term::Key& key, const int code)
{
    switch (code) {
        case 13:  key.code = x::term::KeyCode::Enter; break;
        case 9:   key.code = x::term::KeyCode::Tab; break;
        case 27:  key.code = x::term::KeyCode::Escape; break;
        case 127: case 8: key.code = x::term::KeyCode::Backspace; break;
        default:
            if (code < 32 || code > 0x10FFFF) break;
            key.code = x::term::KeyCode::Char;
            key.ch = static_cast<char32_t>(code);
            break;
    }
}

static bool letter_key_(x::term::Key& key, const char final)
{
    switch (final) {
        case 'A': key.code = x::term::KeyCode::Up; break;
        case 'B': key.code = x::term::KeyCode::Down; break;
        case 'C': key.code = x::term::KeyCode::Right; break;
        case 'D': key.code = x::term::KeyCode::Left; break;
        case 'H': key.code = x::term::KeyCode::Home; break;
        case 'F': key.code = x::term::KeyCode::End; break;
        case 'P': case 'Q': case 'R': case 'S':
            key.code = x::term::KeyCode::Function;
            key.function = static_cast<std::uint8_t>(final - 'P' + 1);
            break;
        default: return false;
    }
    return true;
}

// "CSI n ~"
static void tilde_key_(x::term::Key& key, const int number)
{
    static constexpr std::array<int, 12> FUNCTION = {11, 12, 13, 14, 15, 17, 18, 19, 20, 21, 23, 24};

    switch (number) {
        case 1: case 7: key.code = x::term::KeyCode::Home; return;
        case 4: case 8: key.code = x::term::KeyCode::End; return;
        case 2: key.code = x::term::KeyCode::Insert; return;
        case 3: key.code = x::term::KeyCode::Delete; return;
        case 5: key.code = x::term::KeyCode::PageUp; return;
        case 6: key.code = x::term::KeyCode::PageDown; return;
        default: break;
    }
    const auto it = std::find(FUNCTION.begin(), FUNCTION.end(), number);

    if (it == FUNCTION.end()) return;
    key.code = x::term::KeyCode::Function;
    key.function = static_cast<std::uint8_t>(it - FUNCTION.begin() + 1);
}

// "CSI < buttons ; x ; y M|m"
static void mouse_(const std::vector<int>& params, const char final, std::vector<x::term::Event>& events)
{
    if (params.size() < 3) return;
    const int code = params[0];
    x::term::Mouse mouse;

    mouse.shift = (code & 4) != 0;
    mouse.alt = (code & 8) != 0;
    mouse.ctrl = (code & 16) != 0;
    mouse.at = {std::max(params[1] - 1, 0), std::max(params[2] - 1, 0)};
    if ((code & 64) != 0) mouse.button = static_cast<x::term::MouseButton>(static_cast<int>(x::term::MouseButton::WheelUp) + (code & 3));
    else mouse.button = (code & 3) == 3 ? x::term::MouseButton::None : static_cast<x::term::MouseButton>((code & 3) + 1);
    if ((code & 32) != 0) mouse.action = x::term::MouseAction::Move;
    else mouse.action = final == 'm' ? x::term::MouseAction::Release : x::term::MouseAction::Press;
    events.emplace_back(mouse);
}

// A whole "CSI body final": unknown ones give nothing
static void csi_(std::string_view body, const char final, const bool alt, std::vector<x::term::Event>& events)
{
    const bool mouse = !body.empty() && body.front() == '<';
    std::vector<int> params{0};

    if (mouse) body.remove_prefix(1);
    for (const char c: body) {
        if (c >= '0' && c <= '9') params.back() = std::min(params.back() * 10 + (c - '0'), 0x1FFFFF);
        else if (c == ';' || c == ':') params.push_back(0);
        else return; // private reports: nothing typed
    }
    if (mouse) {
        if (final == 'M' || final == 'm') mouse_(params, final, events);
        return;
    }

    x::term::Key key;
    key.alt = alt;
    if (final == 'Z') {
        key.code = x::term::KeyCode::Tab;
        key.shift = true;
    } else if (final == 'u') {
        code_key_(key, params[0]);
    } else if (final == '~') {
        if (params[0] == 27 && params.size() >= 3) code_key_(key, params[2]);
        else tilde_key_(key, params[0]);
    } else {
        // "CSI row ; column R" is the position of the cursor, F3 is "CSI 1 ; 2..8 R" with a modifier
        const bool modified = params.size() == 2 && params[1] >= 2 && params[1] <= 8;
        if (final == 'R' && !(params[0] == 1 && (params.size() == 1 || modified))) return;
        if (!letter_key_(key, final)) return;
    }
    if (params.size() > 1) modifiers_(key, params[1]);
    if (key.code != x::term::KeyCode::None) events.emplace_back(key);
}

x::term::KeyParser::~KeyParser()
{
    wipe_(this->_pending);
    wipe_(this->_paste);
}

std::vector<x::term::Event> x::term::KeyParser::feed(std::string_view bytes)
{
    std::vector<x::term::Event> events;
    std::size_t pos = 0;

    this->_pending += bytes;
    const std::string_view pending = this->_pending;
    while (pos < pending.size()) {
        const std::string_view rest = pending.substr(pos);

        if (this->_pasting) pos += this->paste_(rest, events);
        else if (rest.starts_with(PASTE_START)) {
            this->_pasting = true;
            pos += PASTE_START.size();
        } else {
            const std::size_t used = this->key_(rest, events, false);

            if (used == 0) break; // the rest of the key is not there yet
            pos += used;
        }
    }

    std::string left = this->_pending.substr(pos);
    wipe_(this->_pending);
    this->_pending = std::move(left);
    // As long as a clipboard: its start and its last byte tell where it ends, and it stays too long to be typed text
    if (this->_pending.size() > KeyParser::REPLY_LIMIT && this->_pending[0] == ESC && reply_(this->_pending[1], this->_pending[2]))
        this->_pending.erase(KeyParser::TYPED_LIMIT, this->_pending.size() - KeyParser::TYPED_LIMIT - 1);
    return events;
}

std::vector<x::term::Event> x::term::KeyParser::flush(void)
{
    std::vector<x::term::Event> events;

    if (this->_pasting) return events;
    if (this->_pending == "\x1b") events.push_back(key_event_(x::term::KeyCode::Escape));
    else if (this->_pending.size() == 2 && this->_pending[0] == ESC) events.push_back(char_event_(static_cast<char32_t>(this->_pending[1]), false, true));
    else if (this->_pending.size() > 2 && this->_pending.size() <= KeyParser::TYPED_LIMIT && this->_pending[0] == ESC && reply_(this->_pending[1], this->_pending[2])) {
        // An answer which never ends: it was typed, Alt then the rest
        events.push_back(char_event_(static_cast<char32_t>(this->_pending[1]), false, true));
        for (std::size_t pos = 2; pos < this->_pending.size();) {
            const std::size_t used = this->key_(std::string_view(this->_pending).substr(pos), events, false);
            if (used == 0) break;
            pos += used;
        }
    }
    wipe_(this->_pending);
    return events;
}

std::size_t x::term::KeyParser::key_(std::string_view bytes, std::vector<x::term::Event>& events, const bool alt)
{
    const unsigned char c = static_cast<unsigned char>(bytes[0]);

    if (bytes[0] == ESC) {
        if (bytes.size() == 1) return 0;
        if (bytes[1] == ESC) { // the first one is the Escape key
            events.push_back(key_event_(x::term::KeyCode::Escape, alt));
            return 1;
        }
        if (bytes[1] == '[') {
            std::size_t end = 2;

            while (end < bytes.size() && static_cast<unsigned char>(bytes[end]) >= 0x20 && static_cast<unsigned char>(bytes[end]) < 0x40)
                ++end;
            if (end == bytes.size()) return bytes.size() > KeyParser::SEQUENCE_LIMIT ? bytes.size() : 0;
            if (static_cast<unsigned char>(bytes[end]) < 0x20) return end; // broken: dropped
            if (bytes[end] == 'M' && end == 2) return bytes.size() < 6 ? 0 : 6; // old mouse report: not asked
            if (bytes[end] == 'R' && this->_positions > 0 && position_(bytes.substr(2, end - 2))) {
                --this->_positions;
                return end + 1;
            }
            csi_(bytes.substr(2, end - 2), bytes[end], alt, events);
            return end + 1;
        }
        if (bytes[1] == 'O') {
            x::term::Key key;

            if (bytes.size() < 3) return 0;
            key.alt = alt;
            if (letter_key_(key, bytes[2])) events.emplace_back(key);
            else if (bytes[2] == 'M') events.push_back(key_event_(x::term::KeyCode::Enter, alt)); // keypad
            return 3;
        }
        if (bytes[1] == ']' || bytes[1] == 'P' || bytes[1] == '_') {
            if (bytes.size() == 2) return 0; // flush() makes it an Alt key
            if (reply_(bytes[1], bytes[2])) {
                const std::optional<std::size_t> used = string_(bytes);
                if (used) return *used;
            }
        }
        const std::size_t used = this->key_(bytes.substr(1), events, true);

        return used == 0 ? 0 : used + 1;
    }

    if (c == '\r' || c == '\n') events.push_back(key_event_(x::term::KeyCode::Enter, alt));
    else if (c == '\t') events.push_back(key_event_(x::term::KeyCode::Tab, alt));
    else if (c == 0x7F || c == '\b') events.push_back(key_event_(x::term::KeyCode::Backspace, alt));
    else if (c == 0) events.push_back(char_event_(U' ', true, alt));
    else if (c <= 0x1A) events.push_back(char_event_(static_cast<char32_t>(U'a' + c - 1), true, alt));
    else if (c < 0x20) events.push_back(char_event_(static_cast<char32_t>(c + 0x40), true, alt));
    else {
        const std::size_t length = x::term::utf8_length(bytes[0]);
        std::size_t pos = 0;

        // Waits for the end of a character, not for one that is broken already
        if (bytes.size() < length && std::all_of(bytes.begin() + 1, bytes.end(), [](const char next) {return (static_cast<unsigned char>(next) & 0xC0U) == 0x80U;})) return 0;
        const char32_t ch = x::term::decode_utf8(bytes, pos);
        events.push_back(char_event_(ch, false, alt));
        return pos;
    }
    return 1;
}

std::size_t x::term::KeyParser::paste_(std::string_view bytes, std::vector<x::term::Event>& events)
{
    const std::size_t before = this->_paste.size();

    // The end marker may be cut between two reads
    this->_paste += bytes;
    const std::size_t found = this->_paste.find(PASTE_END, before < PASTE_END.size() ? 0 : before - PASTE_END.size() + 1);
    if (found == std::string::npos) {
        // Too long: the start kept, and the tail where the marker may begin
        if (this->_paste.size() > KeyParser::PASTE_LIMIT + PASTE_END.size()) {
            this->_paste.erase(KeyParser::PASTE_LIMIT, this->_paste.size() - KeyParser::PASTE_LIMIT - PASTE_END.size() + 1);
            this->_cut = true;
        }
        return bytes.size();
    }
    events.emplace_back(x::term::Paste{this->_paste.substr(0, std::min(found, KeyParser::PASTE_LIMIT)), this->_cut || found > KeyParser::PASTE_LIMIT});
    this->_cut = false;
    wipe_(this->_paste);
    this->_pasting = false;
    return found + PASTE_END.size() - before;
}
