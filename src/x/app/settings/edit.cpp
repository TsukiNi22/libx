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
##  @file edit.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/settings/toml.hpp"
#include "toml_library.hpp"
#include <vector>
#include <map>

namespace {

struct Edits {
    const std::string& text;
    std::vector<std::size_t> lines; // offset of each line
    std::map<std::size_t, std::pair<std::size_t, std::string>> changes; // begin -> <end, replacement>
    std::map<std::size_t, std::string> insertions; // offset -> lines added there
    std::string sections; // added at the end
    bool failed = false; // a change this can't do

    // Offset of a position of toml++: line and column from 1, columns in code points
    std::size_t offset(const toml::source_position& position) const
    {
        std::size_t index = this->lines.at(position.line - 1);

        for (toml::source_index column = 1; column < position.column && index < this->text.size(); ++column)
            for (++index; index < this->text.size() && (static_cast<unsigned char>(this->text[index]) & 0xC0) == 0x80; ++index);
        return index;
    }

    std::size_t nextLine(const std::size_t line) const {return line < this->lines.size() ? this->lines[line] : this->text.size();};
};

} // namespace

// A key of its own line can go: nothing but spaces before, a comment at most after
static void remove_line(Edits& edits, const toml::key& name, const toml::node& node)
{
    const std::size_t begin = edits.offset(name.source().begin);
    const std::size_t line = edits.lines[name.source().begin.line - 1];
    const std::size_t end = edits.offset(node.source().end);
    const std::size_t after = edits.text.find_first_not_of(" \t\r", end);

    if (node.is_table() && !node.as_table()->is_inline()) {edits.failed = true; return;}
    if (edits.text.find_first_not_of(" \t", line) != begin) {edits.failed = true; return;}
    if (after != std::string::npos && edits.text[after] != '\n' && edits.text[after] != '#') {edits.failed = true; return;}
    edits.changes[line] = {edits.nextLine(node.source().end.line), ""};
}

// Is the table written under its own [path] header
static bool has_header(const Edits& edits, const toml::table& table, const std::string& path)
{
    const std::size_t line = edits.lines[table.source().begin.line - 1];
    const std::size_t start = edits.text.find_first_not_of(" \t", line);

    return start != std::string::npos && edits.text.compare(start, path.size() + 2, "[" + path + "]") == 0;
}

// Where a new key of a table goes: after its last value, else after its header; the root: before the sections
static std::size_t insertion_point(const Edits& edits, const toml::table& table, const std::string& path)
{
    toml::source_index last = 0;
    toml::source_index first_section = 0;

    for (const auto &[name, child]: table) {
        const bool section = (child.is_table() && !child.as_table()->is_inline()) || (child.is_array_of_tables() && child.source().begin.column == 1);
        if (!section) last = std::max(last, child.source().end.line);
        else if (first_section == 0 || child.source().begin.line < first_section) first_section = child.source().begin.line;
    }
    if (last > 0) return edits.nextLine(last);
    if (!path.empty()) return edits.nextLine(table.source().begin.line);
    return first_section > 0 ? edits.lines[first_section - 1] : edits.text.size();
}

static void compare(Edits& edits, const toml::table& table, const x::app::Value& before, const x::app::Value& after, const std::string& path)
{
    std::string added;

    for (const auto &[name, value]: before.items()) {
        if (after.contains(name)) continue;
        const auto it = table.find(name);
        if (it == table.end()) {edits.failed = true; return;}
        remove_line(edits, it->first, it->second);
    }

    for (const auto &[name, value]: after.items()) {
        const std::string child = path + (path.empty() ? "" : ".") + x::app::toml_text::key(name);

        // New key
        if (!before.contains(name)) {
            if (value.is_object()) edits.sections += "\n[" + child + "]\n" + x::app::toml_text::table(value, child);
            else added += x::app::toml_text::key(name) + " = " + x::app::toml_text::inline_value(value) + "\n";
            continue;
        }
        if (before.at(name) == value) continue;

        // Changed: inside a section key by key, else the value alone
        const toml::node* node = table.get(name);
        if (node == nullptr) {edits.failed = true; return;}
        if (node->is_table() && !node->as_table()->is_inline()) {
            if (!value.is_object()) {edits.failed = true; return;}
            compare(edits, *node->as_table(), before.at(name), value, child);
        } else
            edits.changes[edits.offset(node->source().begin)] = {edits.offset(node->source().end), x::app::toml_text::inline_value(value)};
    }

    if (added.empty()) return;
    if (path.empty() || has_header(edits, table, path)) edits.insertions[insertion_point(edits, table, path)] += added;
    else edits.sections += "\n[" + path + "]\n" + added;
}

std::optional<std::string> x::app::toml_text::edit(const std::string& text, const x::app::Value& before, const x::app::Value& after)
{
    const std::string source = text.empty() || text.ends_with('\n') ? text : text + "\n";
    Edits edits{source, {0}, {}, {}, "", false};

    for (std::size_t i = source.find('\n'); i != std::string::npos; i = source.find('\n', i + 1))
        edits.lines.push_back(i + 1);

    try {
        const toml::table root = toml::parse(source);
        compare(edits, root, before, after, "");
    } catch (const toml::parse_error&) {
        return std::nullopt;
    }
    if (edits.failed) return std::nullopt;

    // Insertions are replacements of an empty range; a removed or changed range may start at the same offset
    for (const auto &[at, lines]: edits.insertions) {
        auto it = edits.changes.find(at);
        if (it == edits.changes.end()) edits.changes[at] = {at, lines};
        else it->second.second = lines + it->second.second;
    }

    std::string result = source;
    std::size_t limit = source.size();
    for (auto it = edits.changes.rbegin(); it != edits.changes.rend(); ++it) {
        const auto &[begin, change] = *it;
        if (change.first > limit) return std::nullopt; // overlap
        result.replace(begin, change.first - begin, change.second);
        limit = begin;
    }
    result += edits.sections;

    // The proof: the new text reads back as the wanted values
    try {
        if (x::app::toml_text::parse(result, "edit") != after) return std::nullopt;
    } catch (const utils::exception::IException&) {
        return std::nullopt;
    }
    return result;
}
