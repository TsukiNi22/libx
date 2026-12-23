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
##  ASCII case and UTF-8
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/text.hpp"

//----------------------------------------------------------------//
/* DEFINE */
static constexpr char32_t REPLACEMENT = 0xFFFD;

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
