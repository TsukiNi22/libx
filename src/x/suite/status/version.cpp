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
##  @file version.cpp

File Description:
##  Version found in a text and compared
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/suite/status/version.hpp"
#include <algorithm>
#include <regex>

// Digits of any length, no overflow: without the leading zeros, the longer one is the bigger
static std::strong_ordering compare_numbers(std::string_view a, std::string_view b)
{
    a.remove_prefix(std::min(a.find_first_not_of('0'), a.size()));
    b.remove_prefix(std::min(b.find_first_not_of('0'), b.size()));

    if (a.size() != b.size()) return a.size() <=> b.size();
    return a <=> b;
}

// The part before the first `separator`, removed from `text` with it
static std::string_view next_part(std::string_view& text, const char separator)
{
    const std::size_t end = text.find(separator);
    const std::string_view part = text.substr(0, end);

    text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    return part;
}

static bool is_number(std::string_view text)
{
    return !text.empty() && text.find_first_not_of("0123456789") == std::string_view::npos;
}

// -1: pre-release, 0: the release, 1: a build of it
static int suffix_rank(std::string_view suffix)
{
    if (suffix.empty()) return 0;
    return is_number(suffix) ? 1 : -1;
}

std::optional<std::string> x::suite::find_version(std::string_view text)
{
    static const std::regex pattern(R"((?:^|[^A-Za-z0-9.])v?(\d+(?:\.\d+)+(?:-[A-Za-z0-9]+(?:\.[A-Za-z0-9]+)*)?))");
    std::match_results<std::string_view::const_iterator> match;

    if (!std::regex_search(text.begin(), text.end(), match, pattern)) return std::nullopt;
    return match[1].str();
}

std::strong_ordering x::suite::compare_versions(std::string_view a, std::string_view b)
{
    if (a.starts_with('v')) a.remove_prefix(1);
    if (b.starts_with('v')) b.remove_prefix(1);

    std::string_view left = next_part(a, '-');
    std::string_view right = next_part(b, '-');

    while (!left.empty() || !right.empty()) {
        const std::strong_ordering order = compare_numbers(next_part(left, '.'), next_part(right, '.'));
        if (order != 0) return order;
    }

    // What is left of `a` and `b` is their suffix
    if (suffix_rank(a) != suffix_rank(b)) return suffix_rank(a) <=> suffix_rank(b);
    if (is_number(a)) return compare_numbers(a, b);
    return a <=> b;
}
