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
##  @file suggest.cpp

File Description:
##  Suggestions for the word being typed on a command line
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/complete/suggest.hpp"
#include <algorithm>
#include <optional>
#include <cstddef>
#include <cctype>
#include <array>
#include <set>

//----------------------------------------------------------------//
/* DEFINE */
// What ends a command
static constexpr std::array<std::string_view, 12> SEPARATORS = {"|", "||", "&&", ";", "&", "|&", "(", ")", "{", "then", "do", "else"};
static constexpr std::array<std::string_view, 7> REDIRECTIONS = {">", ">>", "<", "2>", "2>>", "&>", ">&"};
// Programs which run the command given to them
static constexpr std::array<std::string_view, 15> WRAPPERS = {"sudo", "doas", "command", "builtin", "exec", "env", "nohup",
    "nice", "time", "timeout", "xargs", "watch", "stdbuf", "setsid", "ionice"};

//----------------------------------------------------------------//
/* STRUCT */
// Where the word being typed stands in its command
struct Position {
    const x::term::CommandSpec* command = nullptr; // nullptr: not in the table
    const x::term::CommandSpec* own = nullptr;     // flags of the sub-command, "git commit"
    const x::term::Subcommand* sub = nullptr;
    const x::term::CommandOption* pending = nullptr; // the option whose value is typed
    std::size_t arguments = 0;                     // already given
};

//----------------------------------------------------------------//
/* FUNCTION */
_nodiscard static std::string_view name_of(std::string_view word)
{
    const std::size_t slash = word.rfind('/');

    return slash == std::string_view::npos ? word : word.substr(slash + 1);
}

_nodiscard static const x::term::CommandOption* find_option(const x::term::CommandSpec* command, std::string_view word)
{
    if (command == nullptr) return nullptr;
    for (const x::term::CommandOption& option: command->options)
        if (std::ranges::find(option.names, word) != option.names.end()) return &option;
    return nullptr;
}

_nodiscard static bool takes_next_word(const x::term::CommandOption* option)
{
    return option != nullptr && option->value != x::term::ArgKind::None && !option->optional;
}

_nodiscard static bool is_assignment(std::string_view word)
{
    const std::size_t equal = word.find('=');

    if (equal == 0 || equal == std::string_view::npos) return false;
    return std::ranges::all_of(word.substr(0, equal), [](const char c) {return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_';});
}

// The words of the last command, its redirections left out
_nodiscard static std::vector<std::string> last_command(const std::vector<std::string>& words)
{
    std::vector<std::string> command;

    for (std::size_t i = 0; i < words.size(); i++) {
        if (std::ranges::find(SEPARATORS, words[i]) != SEPARATORS.end()) command.clear();
        else if (std::ranges::find(REDIRECTIONS, words[i]) != REDIRECTIONS.end()) i++;
        else command.push_back(words[i]);
    }
    return command;
}

/*
 * Variables and wrappers taken off the front. Set: the word typed is for the wrapper itself (the value of one of its
 * flags, the time of timeout)
*/
_nodiscard static std::optional<x::term::ArgKind> strip_wrappers(const x::term::CommandTable& table,
    std::vector<std::string>& words, std::string_view typed)
{
    std::size_t at = 0;

    while (at < words.size()) {
        if (is_assignment(words[at])) {
            at++;
            continue;
        }

        const std::string_view name = name_of(words[at]);

        if (std::ranges::find(WRAPPERS, name) == WRAPPERS.end()) break;
        if (at + 1 == words.size() && typed.starts_with('-')) break; // the flags of the wrapper
        for (at++; at < words.size() && words[at].starts_with('-'); at++) {
            const x::term::CommandOption* option = find_option(table.find(name), words[at]);

            if (!takes_next_word(option)) continue;
            if (at + 1 == words.size()) return option->value;
            at++;
        }
        if (name == "timeout") {
            if (at == words.size()) return x::term::ArgKind::Number;
            at++;
        }
    }
    words.erase(words.begin(), words.begin() + static_cast<std::ptrdiff_t>(std::min(at, words.size())));
    return std::nullopt;
}

_nodiscard static Position locate(const x::term::CommandTable& table, const std::vector<std::string>& words)
{
    Position position;

    position.command = table.find(name_of(words.front()));
    if (position.command == nullptr) return position;
    for (std::size_t i = 1; i < words.size(); i++) {
        const std::string& word = words[i];

        if (word.size() > 1 && word.front() == '-') {
            const x::term::CommandOption* option = find_option(position.own, word);

            if (option == nullptr) option = find_option(position.command, word);
            if (option == nullptr && word.size() > 2 && word[1] != '-') { // "-am": the last flag takes the value
                const std::string last = {'-', word.back()};

                option = find_option(position.own, last);
                if (option == nullptr) option = find_option(position.command, last);
            }
            if (!takes_next_word(option)) continue;
            if (i + 1 == words.size()) position.pending = option;
            i++;
            continue;
        }
        if (position.sub == nullptr && !position.command->subcommands.empty()) {
            const auto found = std::ranges::find(position.command->subcommands, word, &x::term::Subcommand::name);

            if (found != position.command->subcommands.end()) {
                position.sub = &*found;
                position.own = table.find(position.command->name + " " + word);
                continue;
            }
        }
        position.arguments++;
    }
    return position;
}

_nodiscard static std::vector<x::term::Suggestion> values_of(const x::term::ValueSource& values, const x::term::ArgKind kind,
    std::string_view typed, const std::filesystem::path& folder, const std::string& before = "")
{
    std::vector<x::term::Suggestion> suggestions;

    for (const std::string& value: values(kind, typed, folder))
        suggestions.push_back({.value = before + value, .description = "", .kind = kind});
    return suggestions;
}

_nodiscard static bool is_given(const x::term::CommandOption& option, const std::vector<std::string>& words)
{
    return std::ranges::find_first_of(words, option.names) != words.end();
}

// The flags which begin with what is typed, the ones already given left out
_nodiscard static std::vector<x::term::Suggestion> flags_of(const x::term::CommandSpec* command,
    const std::vector<std::string>& words, std::string_view typed)
{
    std::vector<x::term::Suggestion> suggestions;

    if (command == nullptr) return suggestions;
    for (const x::term::CommandOption& option: command->options) {
        if (is_given(option, words)) continue;
        for (const std::string& name: option.names) {
            if (!name.starts_with(typed)) continue;
            suggestions.push_back({name, option.description, x::term::ArgKind::None, option.destructive});
        }
    }
    return suggestions;
}

// Command names: the ones of the table with their description, then the others of PATH
_nodiscard static std::vector<x::term::Suggestion> commands_of(const x::term::CommandTable& table,
    const x::term::ValueSource& values, std::string_view typed, const std::filesystem::path& folder)
{
    std::vector<x::term::Suggestion> suggestions;
    std::set<std::string, std::less<>> seen;

    for (const std::string& name: table.names()) {
        if (!name.starts_with(typed)) continue;
        seen.insert(name);
        suggestions.push_back({name, table.find(name)->description, x::term::ArgKind::Command, false});
    }
    for (const std::string& name: values(x::term::ArgKind::Command, typed, folder))
        if (seen.insert(name).second) suggestions.push_back({name, "", x::term::ArgKind::Command, false});
    std::ranges::sort(suggestions, {}, &x::term::Suggestion::value);
    return suggestions;
}

static void end_word(x::term::CommandLine& line, std::string& word, bool& started)
{
    if (started) line.words.push_back(word);
    word.clear();
    started = false;
}

x::term::CommandLine x::term::split_line(std::string_view text, const std::filesystem::path& folder)
{
    x::term::CommandLine line;
    std::string word;
    bool started = false;
    char quote = 0;

    line.folder = folder;
    for (std::size_t i = 0; i < text.size(); i++) {
        const char c = text[i];

        if (quote != 0) {
            if (c == quote) quote = 0;
            else if (quote == '"' && c == '\\' && i + 1 < text.size() && std::string_view("\"\\$`").find(text[i + 1]) != std::string_view::npos)
                word += text[++i];
            else word += c;
        } else if (c == '\'' || c == '"') {
            quote = c;
            started = true;
        } else if (c == '\\') {
            if (i + 1 < text.size()) word += text[++i];
            started = true;
        } else if (c == ' ' || c == '\t')
            end_word(line, word, started);
        else if (c == '\n') {
            end_word(line, word, started);
            line.words.emplace_back(";");
        } else if (std::string_view("|&;()<>").find(c) != std::string_view::npos) {
            std::string op;

            // "2>" is one operator
            if (c == '>' && word == "2") {
                op = word;
                word.clear();
                started = false;
            }
            end_word(line, word, started);
            op += c;
            while (i + 1 < text.size() && std::string_view("|&>").find(text[i + 1]) != std::string_view::npos && c != '(' && c != ')' && c != ';')
                op += text[++i];
            line.words.push_back(op);
        } else {
            word += c;
            started = true;
        }
    }
    line.typed = word;
    return line;
}

_nodiscard static std::vector<x::term::Suggestion> raw_suggestions(const x::term::CommandTable& table,
    const x::term::CommandLine& line, const x::term::ValueSource& values)
{
    const std::string_view typed = line.typed;

    if (!line.words.empty() && std::ranges::find(REDIRECTIONS, line.words.back()) != REDIRECTIONS.end())
        return values_of(values, x::term::ArgKind::File, typed, line.folder);
    if (typed.starts_with('$'))
        return values_of(values, x::term::ArgKind::Variable, typed.substr(1), line.folder, "$");

    std::vector<std::string> words = last_command(line.words);
    const std::optional<x::term::ArgKind> wrapped = strip_wrappers(table, words, typed);

    if (wrapped.has_value()) return values_of(values, *wrapped, typed, line.folder);
    if (words.empty()) {
        if (typed.find('/') != std::string_view::npos) return values_of(values, x::term::ArgKind::File, typed, line.folder);
        return commands_of(table, values, typed, line.folder);
    }

    const Position position = locate(table, words);

    if (position.command == nullptr) return values_of(values, x::term::ArgKind::File, typed, line.folder);
    if (position.pending != nullptr) return values_of(values, position.pending->value, typed, line.folder);
    if (typed.starts_with('-') || typed.starts_with('+')) {
        const x::term::CommandSpec* flags = position.sub != nullptr ? position.own : position.command;
        const std::size_t equal = typed.find('=');

        if (equal == std::string_view::npos) return flags_of(flags, words, typed);

        const x::term::CommandOption* option = find_option(flags, typed.substr(0, equal));

        if (option == nullptr) return {};
        return values_of(values, option->value, typed.substr(equal + 1), line.folder, std::string(typed.substr(0, equal + 1)));
    }
    if (position.sub == nullptr && position.arguments == 0 && !position.command->subcommands.empty()) {
        std::vector<x::term::Suggestion> subs;

        for (const x::term::Subcommand& sub: position.command->subcommands)
            if (sub.name.starts_with(typed))
                subs.push_back({sub.name, sub.description, x::term::ArgKind::Command, sub.destructive});
        return subs;
    }

    const std::vector<x::term::ArgKind>* kinds = &position.command->arguments;
    bool repeats = position.command->repeats;

    if (position.sub != nullptr) {
        const bool own = position.own != nullptr && !position.own->arguments.empty();

        kinds = own ? &position.own->arguments : &position.sub->arguments;
        repeats = own ? position.own->repeats : position.sub->repeats;
        if (kinds->empty()) return {};
    }
    if (kinds->empty()) return values_of(values, x::term::ArgKind::File, typed, line.folder);
    if (position.arguments < kinds->size())
        return values_of(values, (*kinds)[position.arguments], typed, line.folder);
    if (repeats) return values_of(values, kinds->back(), typed, line.folder);
    return {};
}

std::vector<x::term::Suggestion> x::term::suggest(const x::term::CommandTable& table, const x::term::CommandLine& line,
    const x::term::ValueSource& values)
{
    std::vector<x::term::Suggestion> suggestions = raw_suggestions(table, line, values);

    std::ranges::stable_partition(suggestions, [](const x::term::Suggestion& s) {return !s.destructive;});
    return suggestions;
}

std::string x::term::fill(const std::vector<x::term::Suggestion>& suggestions, std::string_view typed)
{
    if (suggestions.empty()) return std::string(typed);
    if (suggestions.size() == 1) return suggestions.front().value;

    std::string_view common = suggestions.front().value;

    for (const x::term::Suggestion& suggestion: suggestions) {
        const std::string_view value = suggestion.value;
        const std::string_view::const_iterator end = std::ranges::mismatch(common, value).in1;

        common = common.substr(0, static_cast<std::size_t>(end - common.begin()));
    }

    // never the middle of a character of several bytes
    const std::string_view first = suggestions.front().value;
    std::size_t size = common.size();

    while (size > 0 && size < first.size() && (static_cast<unsigned char>(first[size]) & 0xC0) == 0x80)
        size--;
    common = common.substr(0, size);
    for (const x::term::Suggestion& suggestion: suggestions)
        if (suggestion.destructive && suggestion.value == common) return std::string(typed);
    return std::string(common.size() > typed.size() ? common : typed);
}
