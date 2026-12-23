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
##  @file completion.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Arguments
#include <utils/utils.hpp>
#include "x/app/cli/completion.hpp"
#include <algorithm>
#include <cctype>

namespace {

struct Spelling {
    std::string name; // "-t", "-xx", "--tty"
    std::string description;
    bool value = false; // takes an argument
    std::vector<std::string> choices;
};

} // namespace

// Words put in a shell script: nothing a shell would read as code
static std::string safe(const std::string& text)
{
    std::string result;

    for (const char c: text)
        if (std::isalnum(static_cast<unsigned char>(c)) || std::string_view(" _-.,+/=@").find(c) != std::string_view::npos) result += c;
    return result;
}

static std::string join(const std::vector<std::string>& words)
{
    std::string result;

    for (const std::string& word: words)
        result += (result.empty() ? "" : " ") + safe(word);
    return result;
}

// Every spelling of every flag, in a stable order
static std::vector<Spelling> spellings(const utils::arguments::ArgParser& parser, const x::app::Completion& completion)
{
    std::vector<Spelling> result;

    for (const auto &[id, flag]: parser.getFlags()) {
        const auto &[s, f, l, env] = flag.flag;
        const bool value = !flag.options.empty();
        const std::string description = flag.description == "[None]" ? "" : safe(flag.description);
        const auto it = completion.values.find(l);
        const std::vector<std::string> choices = it == completion.values.end()
            ? (id == "completion" ? std::vector<std::string>{"bash", "zsh", "fish"} : std::vector<std::string>{})
            : it->second;

        if (!s.empty()) result.push_back({"-" + safe(s), description, value, choices});
        if (!f.empty()) result.push_back({"-" + safe(f), description, value, choices});
        if (!l.empty()) result.push_back({"--" + safe(l), description, value, choices});
    }
    std::ranges::sort(result, {}, &Spelling::name);
    return result;
}

static std::string bash(const std::vector<Spelling>& flags, const x::app::Completion& completion, const std::string& program, const std::string& function)
{
    std::string cases;
    std::vector<std::string> words;

    for (const Spelling& flag: flags) {
        words.push_back(flag.name);
        if (!flag.value) continue;
        if (flag.choices.empty()) cases += "        " + flag.name + ") return ;;\n";
        else cases += "        " + flag.name + ") COMPREPLY=($(compgen -W \"" + join(flag.choices) + "\" -- \"$cur\")); return ;;\n";
    }
    for (const std::string& command: completion.commands)
        words.push_back(command);

    return function + "() {\n"
        "    local cur=\"${COMP_WORDS[COMP_CWORD]}\" prev=\"${COMP_WORDS[COMP_CWORD-1]}\"\n"
        "    case \"$prev\" in\n" + cases + "    esac\n"
        "    COMPREPLY=($(compgen -W \"" + join(words) + "\" -- \"$cur\"))\n"
        "}\n"
        "complete -o default -F " + function + " " + program + "\n";
}

static std::string zsh(const std::vector<Spelling>& flags, const x::app::Completion& completion, const std::string& program, const std::string& function)
{
    std::string result = "#compdef " + program + "\n" + function + "() {\n    _arguments";

    for (const Spelling& flag: flags) {
        result += " \\\n        '" + flag.name + "[" + flag.description + "]";
        if (flag.value) result += ":value:" + (flag.choices.empty() ? "_files" : "(" + join(flag.choices) + ")");
        result += "'";
    }
    if (!completion.commands.empty()) result += " \\\n        '1:command:(" + join(completion.commands) + ")'";
    result += " \\\n        '*:file:_files'\n}\n";

    // Loaded from the fpath, or sourced
    return result + "if [ \"${funcstack[1]}\" = \"" + function + "\" ]; then " + function + " \"$@\"; else compdef " + function + " " + program + "; fi\n";
}

static std::string fish(const std::vector<Spelling>& flags, const x::app::Completion& completion, const std::string& program)
{
    std::string result;

    for (const Spelling& flag: flags) {
        const std::string option = flag.name.starts_with("--") ? "-l " + flag.name.substr(2)
            : (flag.name.size() == 2 ? "-s " : "-o ") + flag.name.substr(1);
        result += "complete -c " + program + " " + option + " -d '" + flag.description + "'";
        if (flag.value) result += flag.choices.empty() ? " -r" : " -x -a '" + join(flag.choices) + "'";
        result += "\n";
    }
    if (!completion.commands.empty())
        result += "complete -c " + program + " -n __fish_use_subcommand -a '" + join(completion.commands) + "'\n";
    return result;
}

std::optional<x::app::Shell> x::app::shell_named(std::string_view name)
{
    if (name == "bash") return x::app::Shell::Bash;
    if (name == "zsh") return x::app::Shell::Zsh;
    if (name == "fish") return x::app::Shell::Fish;
    return std::nullopt;
}

std::string x::app::completion_script(const x::app::Shell shell, const utils::arguments::ArgParser& parser, const x::app::Completion& completion)
{
    const std::string program = safe(completion.program);
    const std::vector<Spelling> flags = spellings(parser, completion);
    std::string function = "_";

    for (const char c: program)
        function += std::isalnum(static_cast<unsigned char>(c)) ? c : '_';

    switch (shell) {
        case x::app::Shell::Bash: return bash(flags, completion, program, function);
        case x::app::Shell::Zsh:  return zsh(flags, completion, program, function);
        default:                  return fish(flags, completion, program);
    }
}
