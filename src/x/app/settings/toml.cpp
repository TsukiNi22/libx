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
##  @file toml.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/settings/toml.hpp"
#include "toml_library.hpp"
#include <sstream>
#include <cctype>
#include <format>
#include <cmath>

template<typename T>
static std::string text_of(const T& value)
{
    std::ostringstream stream;

    stream << value;
    return stream.str();
}

static x::app::Value to_value(const toml::node& node)
{
    if (const toml::table* table = node.as_table()) {
        x::app::Value result = x::app::Value::object();
        for (const auto &[name, child]: *table)
            result[std::string(name.str())] = to_value(child);
        return result;
    }
    if (const toml::array* array = node.as_array()) {
        x::app::Value result = x::app::Value::array();
        for (const toml::node& child: *array)
            result.push_back(to_value(child));
        return result;
    }
    if (const toml::value<std::string>* text = node.as_string()) return text->get();
    if (const toml::value<std::int64_t>* number = node.as_integer()) return number->get();
    if (const toml::value<double>* number = node.as_floating_point()) return number->get();
    if (const toml::value<bool>* boolean = node.as_boolean()) return boolean->get();
    if (const toml::value<toml::date>* date = node.as_date()) return text_of(date->get());
    if (const toml::value<toml::time>* time = node.as_time()) return text_of(time->get());
    return text_of(node.as_date_time()->get());
}

x::app::Value x::app::toml_text::parse(std::string_view text, const std::string& name)
{
    try {
        return to_value(toml::parse(text));
    } catch (const toml::parse_error& e) {
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser,
            name + ":" + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
}

static std::string quoted_text(std::string_view text)
{
    std::string result = "\"";

    for (const char c: text) {
        switch (c) {
            case '"':  result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\b': result += "\\b";  break;
            case '\t': result += "\\t";  break;
            case '\n': result += "\\n";  break;
            case '\f': result += "\\f";  break;
            case '\r': result += "\\r";  break;
            default:
                if (static_cast<unsigned char>(c) < 0x20 || c == 0x7f) result += std::format("\\u{:04X}", static_cast<unsigned int>(c));
                else result += c;
                break;
        }
    }
    return result + "\"";
}

std::string x::app::toml_text::key(std::string_view name)
{
    bool bare = !name.empty();

    for (const char c: name)
        bare = bare && (std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-');
    return bare ? std::string(name) : quoted_text(name);
}

std::string x::app::toml_text::inline_value(const x::app::Value& value)
{
    if (value.is_string()) return quoted_text(value.get_ref<const std::string&>());
    if (value.is_boolean()) return value.get<bool>() ? "true" : "false";
    if (value.is_number_unsigned() && !std::in_range<std::int64_t>(value.get<std::uint64_t>()))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "integer too large for TOML: " + value.dump());
    if (value.is_number_integer()) return std::to_string(value.get<std::int64_t>());
    if (value.is_number_float()) {
        const double number = value.get<double>();
        if (std::isnan(number)) return "nan";
        if (std::isinf(number)) return number > 0 ? "inf" : "-inf";

        std::string result = std::format("{}", number);
        if (result.find_first_of(".e") == std::string::npos) result += ".0";
        return result;
    }

    std::string result;
    if (value.is_array()) {
        for (const x::app::Value& child: value)
            if (!child.is_null()) result += (result.empty() ? "" : ", ") + x::app::toml_text::inline_value(child);
        return "[" + result + "]";
    }
    for (const auto &[name, child]: value.items())
        if (!child.is_null()) result += (result.empty() ? " " : ", ") + x::app::toml_text::key(name) + " = " + x::app::toml_text::inline_value(child);
    return "{" + result + (result.empty() ? "}" : " }");
}

static bool is_table_array(const x::app::Value& value)
{
    if (!value.is_array() || value.empty()) return false;
    for (const x::app::Value& child: value)
        if (!child.is_object()) return false;
    return true;
}

std::string x::app::toml_text::table(const x::app::Value& values, const std::string& path)
{
    std::string result;
    std::string sections;

    for (const auto &[name, value]: values.items()) {
        const std::string child = path + (path.empty() ? "" : ".") + x::app::toml_text::key(name);
        if (value.is_null()) continue;
        if (value.is_object()) sections += "\n[" + child + "]\n" + x::app::toml_text::table(value, child);
        else if (is_table_array(value)) {
            for (const x::app::Value& element: value)
                sections += "\n[[" + child + "]]\n" + x::app::toml_text::table(element, child);
        } else
            result += x::app::toml_text::key(name) + " = " + x::app::toml_text::inline_value(value) + "\n";
    }
    return result + sections;
}

x::app::Value x::app::toml_text::without_nulls(x::app::Value values)
{
    if (values.is_object()) {
        for (auto it = values.begin(); it != values.end();) {
            if (it->is_null()) {it = values.erase(it); continue;}
            *it = x::app::toml_text::without_nulls(std::move(*it));
            ++it;
        }
    } else if (values.is_array()) {
        x::app::Value kept = x::app::Value::array();
        for (x::app::Value& child: values)
            if (!child.is_null()) kept.push_back(x::app::toml_text::without_nulls(std::move(child)));
        return kept;
    }
    return values;
}
