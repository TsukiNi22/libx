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
##  @file schema.cpp

File Description:
##  JSON schema of the arguments of a tool and their check
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/mcp/schema.hpp"

_nodiscard static x::app::Value typed(const char* type, std::string_view description)
{
    return {{"type", type}, {"description", description}};
}

_nodiscard static bool matches(const x::app::Value& value, std::string_view type)
{
    if (type == "string") return value.is_string();
    if (type == "integer") return value.is_number_integer();
    if (type == "number") return value.is_number();
    if (type == "boolean") return value.is_boolean();
    if (type == "object") return value.is_object();
    if (type == "array") return value.is_array();
    return true; // a type not checked here
}

_nodiscard static std::optional<std::string> check_value(const x::app::Value& declared, const x::app::Value& value, const std::string& name)
{
    const auto type = declared.find("type");

    if (type == declared.end() || !type->is_string()) return std::nullopt;
    if (!matches(value, type->get_ref<const std::string&>())) return "argument " + name + ": expected " + type->get_ref<const std::string&>();

    const auto items = declared.find("items");

    if (!value.is_array() || items == declared.end() || !items->is_object()) return std::nullopt;
    for (const x::app::Value& item: value) {
        const std::optional<std::string> error = check_value(*items, item, name + "[]");

        if (error) return error;
    }
    return std::nullopt;
}

_nodiscard x::app::Value x::mcp::string_property(std::string_view description) // xstyle: ignore CPP-SINGLE-STATEMENT (typed is private to this file)
{
    return typed("string", description);
}

_nodiscard x::app::Value x::mcp::integer_property(std::string_view description) // xstyle: ignore CPP-SINGLE-STATEMENT (typed is private to this file)
{
    return typed("integer", description);
}

_nodiscard x::app::Value x::mcp::number_property(std::string_view description) // xstyle: ignore CPP-SINGLE-STATEMENT (typed is private to this file)
{
    return typed("number", description);
}

_nodiscard x::app::Value x::mcp::boolean_property(std::string_view description) // xstyle: ignore CPP-SINGLE-STATEMENT (typed is private to this file)
{
    return typed("boolean", description);
}

_nodiscard x::app::Value x::mcp::object_property(std::string_view description) // xstyle: ignore CPP-SINGLE-STATEMENT (typed is private to this file)
{
    return typed("object", description);
}

_nodiscard x::app::Value x::mcp::array_property(x::app::Value items, std::string_view description)
{
    x::app::Value result = typed("array", description);

    result["items"] = std::move(items);
    return result;
}

_nodiscard x::app::Value x::mcp::object_schema(x::app::Value properties, const std::vector<std::string>& required)
{
    x::app::Value schema = {{"type", "object"}, {"properties", std::move(properties)}};

    if (!required.empty()) schema["required"] = required;
    return schema;
}

_nodiscard std::optional<std::string> x::mcp::check_arguments(const x::app::Value& schema, const x::app::Value& arguments)
{
    if (!arguments.is_object()) return "the arguments must be an object";

    const auto required = schema.find("required");

    if (required != schema.end()) {
        for (const x::app::Value& key: *required) {
            if (key.is_string() && !arguments.contains(key.get_ref<const std::string&>())) return "missing argument: " + key.get_ref<const std::string&>();
        }
    }

    const auto properties = schema.find("properties");

    if (properties == schema.end()) return std::nullopt;
    for (const auto &[name, declared]: properties->items()) {
        const auto value = arguments.find(name);

        if (value == arguments.end()) continue;

        const std::optional<std::string> error = check_value(declared, *value, name);

        if (error) return error;
    }
    return std::nullopt;
}
