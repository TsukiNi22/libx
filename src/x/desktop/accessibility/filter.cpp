/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file filter.cpp

File Description:
##  What a read of the accessibility keeps, and what is never read
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/accessibility/filter.hpp"
#include <algorithm>
#include <string>
#include <array>

//----------------------------------------------------------------//
/* TOOLS */

// ASCII and Latin-1 capitals lowered, in UTF-8
_nodiscard static std::string folded(std::string_view text)
{
    std::string result(text);

    for (std::size_t i = 0; i < result.size(); i++) {
        const unsigned char byte = static_cast<unsigned char>(result[i]);
        if (byte >= 'A' && byte <= 'Z') {
            result[i] = static_cast<char>(byte + 32);
        } else if (byte == 0xC3 && i + 1 < result.size()) {
            // U+00C0 to U+00DE, but the multiplication sign
            const unsigned char next = static_cast<unsigned char>(result[i + 1]);
            if (next >= 0x80 && next <= 0x9E && next != 0x97) result[i + 1] = static_cast<char>(next + 32);
            i++;
        }
    }
    return result;
}

//----------------------------------------------------------------//
/* FUNCTION */

bool x::desktop::is_interactive_role(std::string_view role)
{
    static constexpr std::array<std::string_view, 14> ROLES = {"button", "link", "textbox", "checkbox", "radio", "combobox", "listitem",
        "menuitem", "tab", "slider", "spinbutton", "switch", "toggle", "treeitem"};

    return std::ranges::find(ROLES, role) != ROLES.end();
}

// xstyle: ignore-next 2 CPP-SINGLE-STATEMENT (uses the case folding of this file)
bool x::desktop::holds_words(std::string_view text, std::string_view words)
{
    return words.empty() || folded(text).find(folded(words)) != std::string::npos;
}

bool x::desktop::element_wanted(const x::desktop::Element& element, const x::desktop::ReadOptions& options)
{
    if (options.interactive && !x::desktop::is_interactive_role(element.role)) return false;
    return x::desktop::holds_words(element.name, options.words) || (!element.secret && x::desktop::holds_words(element.value, options.words));
}

bool x::desktop::is_secret_name(std::string_view name)
{
    static constexpr std::array<std::string_view, 7> LABELS = {"password", "passwd", "passphrase", "passcode", "mot de passe", "contraseña", "passwort"};
    const std::string lowered = folded(name);

    return std::ranges::any_of(LABELS, [&lowered](std::string_view label) {return lowered.find(label) != std::string::npos;});
}

bool x::desktop::is_masked_value(std::string_view value)
{
    // bullet, black circle, bullet operator, star
    static constexpr std::array<std::string_view, 4> MARKS = {"\xE2\x80\xA2", "\xE2\x97\x8F", "\xE2\x88\x99", "*"};

    if (value.empty()) return false;
    while (!value.empty()) {
        const auto mark = std::ranges::find_if(MARKS, [value](std::string_view one) {return value.starts_with(one);});
        if (mark == MARKS.end()) return false;
        value.remove_prefix(mark->size());
    }
    return true;
}
