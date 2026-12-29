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
##  @file text.cpp

File Description:
##  ASCII case, words of a text, quoting for a shell and UTF-8
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/text.hpp"
#include <algorithm>

//----------------------------------------------------------------//
/* DEFINE */
static constexpr char32_t REPLACEMENT = 0xFFFD;
static constexpr std::string_view BLANKS = " \t\n\r\f\v";
// Read as itself by a shell wherever it is: no '=' (an assignment) nor '~' (a home)
static constexpr std::string_view SHELL_PLAIN = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_./:,+@%";

// Parts of a std::string or of a std::string_view, the same way
template<typename Part>
_nodiscard static std::string joined(std::span<const Part> parts, std::string_view separator)
{
    std::string text;

    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i != 0) text += separator;
        text += parts[i];
    }
    return text;
}

//----------------------------------------------------------------//
/* FUNCTION */
std::string x::app::lower(std::string_view text)
{
    std::string result(text);

    for (char& c: result) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return result;
}

std::string_view x::app::trim(std::string_view text)
{
    const std::size_t first = text.find_first_not_of(BLANKS);

    if (first == std::string_view::npos) return {};
    return text.substr(first, text.find_last_not_of(BLANKS) - first + 1);
}

std::vector<std::string_view> x::app::split(std::string_view text, const char separator, const bool empty)
{
    std::vector<std::string_view> parts;
    std::size_t start = 0;

    if (text.empty()) return parts;
    while (start <= text.size()) {
        const std::size_t end = std::min(text.find(separator, start), text.size());

        if (empty || end != start) parts.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    return parts;
}

std::string x::app::join(std::span<const std::string> parts, std::string_view separator) // xstyle: ignore CPP-SINGLE-STATEMENT (joined is private to this file)
{
    return joined(parts, separator);
}

std::string x::app::join(std::span<const std::string_view> parts, std::string_view separator) // xstyle: ignore CPP-SINGLE-STATEMENT (joined is private to this file)
{
    return joined(parts, separator);
}

std::string x::app::shell_quote(std::string_view word)
{
    if (!word.empty() && word.find_first_not_of(SHELL_PLAIN) == std::string_view::npos) return std::string(word);

    std::string quoted = "'";

    for (const char c: word) {
        if (c == '\'') quoted += "'\\''"; // closed, a quote alone, opened again
        else quoted += c;
    }
    quoted += '\'';
    return quoted;
}

bool x::app::is_reserved_name(std::string_view name)
{
    std::string stem = x::app::lower(name.substr(0, name.find_first_of(".:")));

    while (stem.ends_with(' ')) stem.pop_back(); // "con .txt" is the console too
    if (stem == "con" || stem == "prn" || stem == "aux" || stem == "nul" || stem == "conin$" || stem == "conout$") return true;
    if (!stem.starts_with("com") && !stem.starts_with("lpt")) return false;

    const std::string_view number = std::string_view(stem).substr(3);
    if (number.size() == 1) return number.front() >= '0' && number.front() <= '9';
    return number == "\u00b9" || number == "\u00b2" || number == "\u00b3"; // superscript digits
}

std::size_t x::app::utf8_length(const char first)
{
    const unsigned char byte = static_cast<unsigned char>(first);

    if (byte >= 0xC2 && byte <= 0xDF) return 2;
    if (byte >= 0xE0 && byte <= 0xEF) return 3;
    if (byte >= 0xF0 && byte <= 0xF4) return 4;
    return 1;
}

char32_t x::app::decode_utf8(std::string_view text, std::size_t& pos)
{
    const unsigned char byte = static_cast<unsigned char>(text[pos]);
    const std::size_t length = x::app::utf8_length(text[pos]);

    if (byte < 0x80) {++pos; return byte;}
    if (length == 1 || pos + length > text.size()) {++pos; return REPLACEMENT;} // stray or cut
    char32_t ch = byte & (0x7FU >> length);

    for (std::size_t i = 1; i < length; ++i) {
        const unsigned char next = static_cast<unsigned char>(text[pos + i]);

        if ((next & 0xC0U) != 0x80U) {++pos; return REPLACEMENT;}
        ch = (ch << 6) | (next & 0x3FU);
    }
    // Overlong forms, surrogates and out of Unicode refused
    const char32_t min = length == 2 ? 0x80 : (length == 3 ? 0x800 : 0x10000);
    if (ch < min || ch > 0x10FFFF || (ch >= 0xD800 && ch <= 0xDFFF)) {++pos; return REPLACEMENT;}
    pos += length;
    return ch;
}

void x::app::encode_utf8(const char32_t value, std::string& out)
{
    const char32_t ch = value > 0x10FFFF || (value >= 0xD800 && value <= 0xDFFF) ? REPLACEMENT : value;

    if (ch < 0x80) out.push_back(static_cast<char>(ch));
    else if (ch < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (ch >> 6)));
        out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
    } else if (ch < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (ch >> 12)));
        out.push_back(static_cast<char>(0x80 | ((ch >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (ch >> 18)));
        out.push_back(static_cast<char>(0x80 | ((ch >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((ch >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
    }
}

std::u32string x::app::to_utf32(std::string_view text)
{
    std::u32string out;
    std::size_t pos = 0;

    while (pos < text.size())
        out.push_back(x::app::decode_utf8(text, pos));
    return out;
}

std::string x::app::to_utf8(std::u32string_view text)
{
    std::string out;

    for (const char32_t ch: text)
        x::app::encode_utf8(ch, out);
    return out;
}

bool x::app::is_utf8(std::string_view text)
{
    for (std::size_t pos = 0; pos < text.size();) {
        const std::size_t before = pos;

        // A replacement character written as such takes 3 bytes: of 1, it stands for what could not be read
        if (x::app::decode_utf8(text, pos) == REPLACEMENT && pos - before == 1) return false;
    }
    return true;
}

std::vector<std::string_view> x::app::utf8_parts(std::string_view text, const std::size_t max)
{
    std::vector<std::string_view> parts;
    std::size_t pos = 0;

    while (pos < text.size()) {
        std::size_t end = pos + std::min(max, text.size() - pos);

        // Back to the first byte of the character the limit falls in
        while (end < text.size() && end > pos && (static_cast<unsigned char>(text[end]) & 0xC0U) == 0x80U) --end;
        if (end == pos) end = pos + std::min(x::app::utf8_length(text[pos]), text.size() - pos);
        parts.push_back(text.substr(pos, end - pos));
        pos = end;
    }
    return parts;
}
