/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 29/12/2026 by @author Tsukini

File Name:
##  @file Table.cpp

File Description:
##  Read the table of the common commands
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/term/complete/Table.hpp"
#include "tables.hpp"
#include <algorithm>
#include <optional>
#include <format>
#include <array>

//----------------------------------------------------------------//
/* DEFINE */
static constexpr std::array<std::pair<std::string_view, x::term::ArgKind>, 16> KINDS = {{
    {"text", x::term::ArgKind::Text}, {"number", x::term::ArgKind::Number}, {"file", x::term::ArgKind::File},
    {"folder", x::term::ArgKind::Folder}, {"command", x::term::ArgKind::Command}, {"pid", x::term::ArgKind::Pid},
    {"user", x::term::ArgKind::User}, {"group", x::term::ArgKind::Group}, {"service", x::term::ArgKind::Service},
    {"host", x::term::ArgKind::Host}, {"interface", x::term::ArgKind::Interface},
    {"package", x::term::ArgKind::Package}, {"signal", x::term::ArgKind::Signal},
    {"device", x::term::ArgKind::Device}, {"branch", x::term::ArgKind::Branch},
    {"variable", x::term::ArgKind::Variable},
}};

//----------------------------------------------------------------//
/* FUNCTION */
_nodiscard static std::string_view trimmed(std::string_view text)
{
    while (!text.empty() && (text.front() == ' ' || text.front() == '\t'))
        text.remove_prefix(1);
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t' || text.back() == '\r'))
        text.remove_suffix(1);
    return text;
}

_nodiscard static std::vector<std::string_view> words_of(std::string_view text)
{
    std::vector<std::string_view> words;

    for (text = trimmed(text); !text.empty(); text = trimmed(text)) {
        const std::size_t end = std::min(text.find_first_of(" \t"), text.size());

        words.push_back(text.substr(0, end));
        text.remove_prefix(end);
    }
    return words;
}

_nodiscard static std::optional<x::term::ArgKind> kind_named(std::string_view name)
{
    for (const auto &[word, kind]: KINDS)
        if (word == name) return kind;
    return std::nullopt;
}

// "file..." : the last kind may be given again
_nodiscard static bool read_arguments(const std::vector<std::string_view>& words, const std::size_t from,
    std::vector<x::term::ArgKind>& arguments, bool& repeats)
{
    for (std::size_t i = from; i < words.size(); i++) {
        std::string_view word = words[i];

        if (word.ends_with("...")) {
            word.remove_suffix(3);
            repeats = true;
        }
        const std::optional<x::term::ArgKind> kind = kind_named(word);

        if (!kind.has_value()) return false;
        arguments.push_back(*kind);
    }
    return true;
}

// "-n --lines=number", "--color[=text]"
_nodiscard static bool read_option(std::string_view names, x::term::CommandOption& option)
{
    for (std::string_view word: words_of(names)) {
        std::size_t equal = word.find('=');

        if (equal != std::string_view::npos) {
            std::string_view kind = word.substr(equal + 1);

            if (equal > 0 && word[equal - 1] == '[' && kind.ends_with(']')) {
                kind.remove_suffix(1);
                option.optional = true;
                equal--;
            }
            const std::optional<x::term::ArgKind> value = kind_named(kind);

            if (!value.has_value()) return false;
            option.value = *value;
            word = word.substr(0, equal);
        }
        if (word.size() < 2 || (word.front() != '-' && word.front() != '+')) return false;
        option.names.emplace_back(word);
    }
    return !option.names.empty();
}

_nodiscard static bool read_line(std::string_view line, x::term::CommandSpec& command)
{
    const bool destructive = line.starts_with('!');

    if (destructive) line.remove_prefix(1);
    if (line.starts_with("= "))
        return !destructive && read_arguments(words_of(line.substr(2)), 0, command.arguments, command.repeats);

    const std::size_t bar = line.find('|');

    if (bar == std::string_view::npos) return false;

    const std::string_view left = trimmed(line.substr(0, bar));
    const std::string description(trimmed(line.substr(bar + 1)));

    if (left.starts_with("> ")) {
        const std::vector<std::string_view> words = words_of(left.substr(2));
        x::term::Subcommand sub;

        if (words.empty() || !read_arguments(words, 1, sub.arguments, sub.repeats)) return false;
        sub.name = words.front();
        sub.destructive = destructive;
        sub.description = description;
        command.subcommands.push_back(std::move(sub));
        return true;
    }

    x::term::CommandOption option;

    if (!read_option(left, option)) return false;
    option.destructive = destructive;
    option.description = description;
    command.options.push_back(std::move(option));
    return true;
}

void x::term::CommandTable::parse(std::string_view text, const std::string& source)
{
    x::term::CommandSpec* command = nullptr;

    for (std::size_t number = 1; !text.empty(); number++) {
        const std::size_t end = std::min(text.find('\n'), text.size());
        const std::string_view line = trimmed(text.substr(0, end));
        bool read = true;

        text.remove_prefix(std::min(end + 1, text.size()));
        if (line.empty() || line.starts_with('#')) continue;
        // "[[] check a condition" is the command "["
        if (line.front() == '[') {
            const std::size_t close = line.find(']', 2);

            read = close != std::string_view::npos;
            if (read) {
                const std::string name(line.substr(1, close - 1));

                command = &this->_commands[name];
                command->name = name;
                command->description = trimmed(line.substr(close + 1));
            }
        } else
            read = command != nullptr && read_line(line, *command);
        if (!read)
            throw utils::exception::ErrorException(utils::exception::InternalCode::Parser,
                std::format("{}:{}: not a line of a command table: {}", source, number, line));
    }
}

const x::term::CommandSpec* x::term::CommandTable::find(std::string_view name) const
{
    const auto found = this->_commands.find(name);

    return found == this->_commands.end() ? nullptr : &found->second;
}

std::vector<std::string> x::term::CommandTable::names(void) const
{
    std::vector<std::string> names;

    for (const auto &[name, command]: this->_commands)
        if (name.find(' ') == std::string::npos) names.push_back(name);
    return names;
}

const x::term::CommandTable& x::term::common_commands(void)
{
    static const x::term::CommandTable table = [] {
        x::term::CommandTable built;

        for (const std::string_view part: x::term::completion_tables())
            built.parse(part, "libx table");
        return built;
    }();

    return table;
}
