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
##  @file keys.cpp

File Description:
##  Names of the keys to the code points WebDriver gives them
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/web/keys.hpp"
#include "x/app/text.hpp"
#include <algorithm>
#include <string>
#include <vector>
#include <array>

//----------------------------------------------------------------//
/* DEFINE */
// <name in lower case, code point of WebDriver>
static constexpr std::array<std::pair<std::string_view, std::string_view>, 34> NAMES{{
    {"ctrl", "\uE009"}, {"shift", "\uE008"}, {"alt", "\uE00A"}, {"meta", "\uE03D"},
    {"tab", "\uE004"}, {"return", "\uE006"}, {"enter", "\uE007"}, {"escape", "\uE00C"}, {"esc", "\uE00C"},
    {"space", "\uE00D"}, {"backspace", "\uE003"}, {"delete", "\uE017"}, {"insert", "\uE016"},
    {"left", "\uE012"}, {"up", "\uE013"}, {"right", "\uE014"}, {"down", "\uE015"},
    {"home", "\uE011"}, {"end", "\uE010"}, {"pageup", "\uE00E"}, {"pagedown", "\uE00F"},
    {"f1", "\uE031"}, {"f2", "\uE032"}, {"f3", "\uE033"}, {"f4", "\uE034"}, {"f5", "\uE035"}, {"f6", "\uE036"},
    {"f7", "\uE037"}, {"f8", "\uE038"}, {"f9", "\uE039"}, {"f10", "\uE03A"}, {"f11", "\uE03B"}, {"f12", "\uE03C"},
    {"plus", "+"},
}};

// Code points of the text, not its bytes
static std::size_t length_of(std::string_view text)
{
    return static_cast<std::size_t>(std::ranges::count_if(text, [](const char c) {return (static_cast<unsigned char>(c) & 0xC0) != 0x80;}));
}

static std::string value_of(std::string_view key, std::string_view keys)
{
    const std::string wanted = x::app::lower(key);
    const auto it = std::ranges::find(NAMES, std::string_view{wanted}, &std::pair<std::string_view, std::string_view>::first);

    if (it != NAMES.end()) return std::string(it->second);
    if (length_of(key) != 1)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Browser: unknown keys: " + std::string(keys));
    return std::string(key);
}

x::app::Value x::testkit::keys::actions(std::string_view keys)
{
    std::vector<std::string> values;
    x::app::Value list = x::app::Value::array();
    std::string_view rest = keys;
    bool shift = false;

    while (true) {
        // A '+' in the first place is the key itself
        const std::size_t plus = rest.find('+', 1);
        const std::string_view key = rest.substr(0, plus);

        values.push_back(value_of(key, keys));
        if (plus == std::string_view::npos) break;
        shift = shift || x::app::lower(key) == "shift";
        rest.remove_prefix(plus + 1);
    }
    // A letter is written as the keyboard does: "Ctrl+K" is Ctrl and k
    if (values.size() > 1 && !shift && values.back().size() == 1) values.back() = x::app::lower(values.back());

    for (const std::string& value: values)
        list.push_back({{"type", "keyDown"}, {"value", value}});
    for (auto it = values.rbegin(); it != values.rend(); ++it)
        list.push_back({{"type", "keyUp"}, {"value", *it}});
    return x::app::Value{{"actions", x::app::Value::array({{{"type", "key"}, {"id", "keyboard"}, {"actions", std::move(list)}}})}};
}
