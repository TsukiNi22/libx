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
##  @file Document.cpp

File Description:
##  Settings file read and written by dotted keys
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/settings/Document.hpp"
#include "x/app/settings/toml.hpp"
#include "x/app/paths/files.hpp"

std::string x::app::string_member(const x::app::Value& object, const char* key)
{
    if (!object.is_object()) return "";

    const x::app::Value::const_iterator it = object.find(key);

    return it != object.end() && it->is_string() ? it->get<std::string>() : std::string();
}

const x::app::Value* x::app::find_key(const x::app::Value& root, std::string_view key)
{
    const x::app::Value* node = &root;

    while (true) {
        const std::size_t end = key.find('.');
        if (!node->is_object()) return nullptr;

        const auto it = node->find(key.substr(0, end));
        if (it == node->end()) return nullptr;
        node = &*it;
        if (end == std::string_view::npos) return node;
        key.remove_prefix(end + 1);
    }
}

x::app::Value& x::app::make_key(x::app::Value& root, std::string_view key)
{
    x::app::Value* node = &root;

    while (true) {
        const std::size_t end = key.find('.');
        if (!node->is_object()) *node = x::app::Value::object();

        node = &(*node)[std::string(key.substr(0, end))];
        if (end == std::string_view::npos) return *node;
        key.remove_prefix(end + 1);
    }
}

bool x::app::erase_key(x::app::Value& root, std::string_view key)
{
    const std::size_t dot = key.rfind('.');
    x::app::Value* parent = &root;

    if (dot != std::string_view::npos)
        parent = const_cast<x::app::Value*>(x::app::find_key(root, key.substr(0, dot))); // root is not const
    if (parent == nullptr || !parent->is_object()) return false;
    return parent->erase(std::string(key.substr(dot == std::string_view::npos ? 0 : dot + 1))) > 0;
}

x::app::Document::Document(std::filesystem::path file)
: x::app::Document(file, file.extension() == ".toml" ? x::app::Format::Toml : x::app::Format::Json)
{
    /* Nothing */
}

x::app::Document::Document(std::filesystem::path file, const x::app::Format format)
: _file{std::move(file)}, _format{format}
{
    /* Nothing */
}

bool x::app::Document::load(void)
{
    std::optional<std::string> text = x::app::read_file(this->_file);

    this->_broken = false;
    this->_values = x::app::Value::object();
    this->_saved = nullptr;
    this->_text.clear();
    if (!text.has_value()) return false;

    this->_broken = true; // until the content is proven valid
    x::app::Value values;
    if (this->_format == x::app::Format::Toml)
        values = x::app::toml_text::parse(*text, this->_file.string());
    else {
        try {
            values = x::app::Value::parse(*text);
        } catch (const x::app::Value::exception& e) { // also a number too large
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, this->_file.string() + ": " + e.what());
        }
        if (!values.is_object())
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, this->_file.string() + ": not an object");
    }
    this->_broken = false;
    this->_values = values;
    this->_saved = std::move(values);
    this->_text = std::move(*text);
    return true;
}

void x::app::Document::save(void)
{
    if (this->_broken)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "invalid file kept as it is: " + this->_file.string());

    x::app::Value values = this->_values;
    std::string text;

    if (this->_format == x::app::Format::Toml) {
        values = x::app::toml_text::without_nulls(std::move(values));
        if (values == this->_saved) return;

        const std::optional<std::string> edited = this->_saved.is_null() ? std::nullopt
            : x::app::toml_text::edit(this->_text, this->_saved, values);
        if (edited.has_value()) text = *edited;
        else {
            // Written from the values: the file of the user is kept beside
            if (!this->_saved.is_null()) x::app::write_file(this->_file.string() + ".bak", this->_text);
            text = x::app::toml_text::table(values, "");
        }
    } else {
        if (values == this->_saved) return;
        text = values.dump(4, ' ', false, x::app::Value::error_handler_t::replace) + "\n";
    }

    x::app::write_file(this->_file, text);
    this->_saved = std::move(values);
    this->_text = std::move(text);
}

x::app::Value x::app::parse_toml(std::string_view text, const std::string& name) // xstyle: ignore CPP-SINGLE-STATEMENT (toml++ stays private)
{
    return x::app::toml_text::parse(text, name);
}
