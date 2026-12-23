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
##  @file Texts.cpp

File Description:
##  Texts in English and French, their places and the language of the system
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/design/tables.hpp"
#include "x/design/Texts.hpp"
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <format>

std::string_view x::design::Texts::find_(std::string_view key) const
{
    const bool french = this->_language == x::design::Language::Fr;
    const auto added = this->_added.find(key);

    if (added != this->_added.end()) return french ? added->second.fr : added->second.en;

    const auto it = std::ranges::lower_bound(x::design::builtin_texts, key, {}, &x::design::Text::key);
    if (it == x::design::builtin_texts.end() || it->key != key) return {};
    return french ? it->fr : it->en;
}

void x::design::Texts::add(std::string key, std::string en, std::string fr)
{
    this->_added.insert_or_assign(std::move(key), Entry{std::move(en), std::move(fr)});
}

void x::design::Texts::load(const x::app::Value& texts)
{
    if (!texts.is_object())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Texts: an object of keys is expected");

    // Checked as a whole first: a wrong entry adds nothing
    for (const auto& [key, value]: texts.items()) {
        const x::app::Value& entry = value;
        if (!entry.is_object() || !entry.contains("en") || !entry.contains("fr") || !entry.at("en").is_string() || !entry.at("fr").is_string())
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Texts: \"" + key + "\" needs the strings \"en\" and \"fr\"");
    }
    for (const auto& [key, value]: texts.items())
        this->add(key, value.at("en").get<std::string>(), value.at("fr").get<std::string>());
}

std::string x::design::Texts::get(std::string_view key) const
{
    const std::string_view text = this->find_(key);

    if (text.empty()) return std::format("⟦{}⟧", key);
    return std::string(text);
}

std::string x::design::Texts::plural(std::string_view key, const std::size_t n) const
{
    // French keeps the singular for 0
    const bool one = n == 1 || (n == 0 && this->_language == x::design::Language::Fr);
    const std::string count = std::to_string(n);

    return this->get(std::format("{}.{}", key, one ? "one" : "other"), {{"n", count}});
}

x::design::Language x::design::parse_language(std::string_view name, const x::design::Language fallback)
{
    std::string code;

    // "fr", "fr_FR.UTF-8", "fr-CA": the part before the country
    for (const char c: name) {
        if (!std::isalpha(static_cast<unsigned char>(c))) break;
        code += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    if (code == "fr") return x::design::Language::Fr;
    if (code == "en") return x::design::Language::En;
    return fallback;
}

x::design::Language x::design::system_language(void)
{
    for (const char* name: {"LC_ALL", "LC_MESSAGES", "LANG"}) {
        const char* value = std::getenv(name);
        if (value != nullptr && *value != '\0') return x::design::parse_language(value);
    }
    return x::design::Language::En;
}

x::design::Language x::design::resolve_language(std::string_view setting)
{
    if (setting.empty() || setting == "auto") return x::design::system_language();
    return x::design::parse_language(setting);
}

std::string x::design::fill(std::string_view text, const x::design::Values values)
{
    std::string filled;

    filled.reserve(text.size());
    while (!text.empty()) {
        const std::size_t open = text.find('{');
        const std::size_t close = open == std::string_view::npos ? open : text.find('}', open);

        if (close == std::string_view::npos) break;
        const std::string_view name = text.substr(open + 1, close - open - 1);
        const auto it = std::ranges::find(values, name, &std::pair<std::string_view, std::string_view>::first);

        filled += text.substr(0, open);
        filled += it == values.end() ? text.substr(open, close - open + 1) : it->second;
        text.remove_prefix(close + 1);
    }
    filled += text;
    return filled;
}
