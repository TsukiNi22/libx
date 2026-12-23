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
##  @file unicode.cpp

File Description:
##  Width of the characters and their ASCII look-alikes
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/text/unicode.hpp"
#include <algorithm>
#include <array>

// <first, last> code points of a range, sorted
struct Range {
    char32_t first;
    char32_t last;
};

// Combining marks and invisible characters: no cell
static constexpr Range ZERO[] = {
    {0x0300, 0x036F}, {0x0483, 0x0489}, {0x0591, 0x05BD}, {0x05BF, 0x05BF}, {0x05C1, 0x05C2}, {0x05C4, 0x05C7},
    {0x0610, 0x061A}, {0x064B, 0x065F}, {0x0670, 0x0670}, {0x06D6, 0x06DC}, {0x06DF, 0x06E4}, {0x06E7, 0x06ED},
    {0x0900, 0x0902}, {0x093A, 0x093A}, {0x093C, 0x093C}, {0x0941, 0x0948}, {0x094D, 0x094D}, {0x0951, 0x0957},
    {0x0962, 0x0963}, {0x0E31, 0x0E31}, {0x0E34, 0x0E3A}, {0x0E47, 0x0E4E}, {0x1AB0, 0x1AFF}, {0x1DC0, 0x1DFF},
    {0x200B, 0x200F}, {0x202A, 0x202E}, {0x2060, 0x2064}, {0x20D0, 0x20FF}, {0xFE00, 0xFE0F}, {0xFE20, 0xFE2F},
    {0xFEFF, 0xFEFF}, {0xE0000, 0xE01EF},
};

// East Asian wide and emoji: two cells
static constexpr Range WIDE[] = {
    {0x1100, 0x115F}, {0x231A, 0x231B}, {0x2329, 0x232A}, {0x23E9, 0x23EC}, {0x23F0, 0x23F0}, {0x23F3, 0x23F3},
    {0x25FD, 0x25FE}, {0x2614, 0x2615}, {0x2648, 0x2653}, {0x267F, 0x267F}, {0x2693, 0x2693}, {0x26A1, 0x26A1},
    {0x26AA, 0x26AB}, {0x26BD, 0x26BE}, {0x26C4, 0x26C5}, {0x26CE, 0x26CE}, {0x26D4, 0x26D4}, {0x26EA, 0x26EA},
    {0x26F2, 0x26F3}, {0x26F5, 0x26F5}, {0x26FA, 0x26FA}, {0x26FD, 0x26FD}, {0x2705, 0x2705}, {0x270A, 0x270B},
    {0x2728, 0x2728}, {0x274C, 0x274C}, {0x274E, 0x274E}, {0x2753, 0x2755}, {0x2757, 0x2757}, {0x2795, 0x2797},
    {0x27B0, 0x27B0}, {0x27BF, 0x27BF}, {0x2B1B, 0x2B1C}, {0x2B50, 0x2B50}, {0x2B55, 0x2B55}, {0x2E80, 0x303E},
    {0x3041, 0x4DBF}, {0x4E00, 0xA4CF}, {0xA960, 0xA97F}, {0xAC00, 0xD7A3}, {0xF900, 0xFAFF}, {0xFE10, 0xFE19},
    {0xFE30, 0xFE6F}, {0xFF00, 0xFF60}, {0xFFE0, 0xFFE6}, {0x16FE0, 0x16FE4}, {0x17000, 0x18CFF}, {0x1AFF0, 0x1B2FF},
    {0x1F004, 0x1F004}, {0x1F0CF, 0x1F0CF}, {0x1F18E, 0x1F18E}, {0x1F191, 0x1F19A}, {0x1F200, 0x1F251}, {0x1F300, 0x1F64F},
    {0x1F680, 0x1F6FF}, {0x1F7E0, 0x1F7EB}, {0x1F900, 0x1F9FF}, {0x1FA70, 0x1FAFF}, {0x20000, 0x2FFFD}, {0x30000, 0x3FFFD},
};

template<std::size_t N>
static bool in_(const Range (&ranges)[N], const char32_t ch)
{
    const Range* after = std::upper_bound(ranges, ranges + N, ch, [](const char32_t value, const Range& range) {return value < range.first;});

    return after != ranges && ch <= (after - 1)->last;
}

int x::term::char_width(const char32_t ch)
{
    if (ch < 0x20 || (ch >= 0x7F && ch < 0xA0)) return 0;
    if (ch < 0x300) return 1;
    if (in_(ZERO, ch)) return 0;
    return in_(WIDE, ch) ? 2 : 1;
}

char x::term::ascii_of(const char32_t ch)
{
    if (ch < 0x80) return static_cast<char>(ch);
    if (ch >= 0x2500 && ch <= 0x257F) { // box drawing: lines, else a corner or a junction
        if (ch == 0x2500 || ch == 0x2501 || ch == 0x2550) return '-';
        return ch == 0x2502 || ch == 0x2503 || ch == 0x2551 ? '|' : '+';
    }
    switch (ch) {
        case U'▸': case U'▶': case U'→': case U'»': case U'›': return '>';
        case U'◂': case U'◀': case U'←': case U'«': case U'‹': return '<';
        case U'↑': case U'▲': return '^';
        case U'↓': case U'▼': return 'v';
        case U'●': case U'•': return '*';
        case U'○': return 'o';
        case U'█': case U'▓': case U'▌': return '#';
        case U'▒': return ':';
        case U'░': case U'·': return '.';
        case U'▀': return '"';
        case U'▄': return '_';
        case U'…': return '~';
        case U'×': case U'✕': case U'✗': return 'x';
        case U'✓': case U'✔': return 'v';
        case U'é': case U'è': case U'ê': case U'ë': return 'e';
        case U'à': case U'â': case U'ä': return 'a';
        case U'î': case U'ï': return 'i';
        case U'ô': case U'ö': return 'o';
        case U'ù': case U'û': case U'ü': return 'u';
        case U'ç': return 'c';
        default: break;
    }
    return '?';
}
