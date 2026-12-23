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
##  @file common.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Arguments
#include <utils/utils.hpp>
#include "x/app/cli/completion.hpp"
#include "x/app/cli/common.hpp"

static bool has(const x::app::CommonFlag flags, const x::app::CommonFlag flag)
{
    return (static_cast<unsigned int>(flags) & static_cast<unsigned int>(flag)) != 0;
}

static void add(utils::arguments::ArgParser& parser, const std::string& id, std::string letter, const std::string& description,
    const std::vector<std::tuple<std::string, bool, std::function<std::optional<std::string>(const std::string&)>>>& options = {})
{
    for (const auto &[other, flag]: parser.getFlags()) {
        const auto &[s, f, l, env] = flag.flag;
        if (other == id || f == id || l == id) return;
        if (s == letter) letter = "";
    }
    parser.setFlag(id, {letter, "", id, ""}, options, description);
}

void x::app::add_common_flags(utils::arguments::ArgParser& parser, const x::app::CommonFlag flags)
{
    const std::function<std::optional<std::string>(const std::string&)> shell = [](const std::string& value) -> std::optional<std::string> {
        if (x::app::shell_named(value).has_value()) return std::nullopt;
        return "bash, zsh or fish";
    };

    if (has(flags, x::app::CommonFlag::Tty)) add(parser, "tty", "t", "Terminal interface");
    if (has(flags, x::app::CommonFlag::Gui)) add(parser, "gui", "g", "Window interface");
    if (has(flags, x::app::CommonFlag::Web)) add(parser, "web", "", "Web interface");
    if (has(flags, x::app::CommonFlag::Json)) add(parser, "json", "", "JSON output");
    if (has(flags, x::app::CommonFlag::Doctor)) add(parser, "doctor", "", "Check the dependencies and the backends");
    if (has(flags, x::app::CommonFlag::Completion)) add(parser, "completion", "", "Completion script of a shell", {{"shell", true, shell}});
    if (has(flags, x::app::CommonFlag::Version)) add(parser, "version", "V", "Version");
}

x::app::Common x::app::read_common(const utils::arguments::ParsedUsages& parsed)
{
    x::app::Common common;

    for (const utils::arguments::ParsedUsage& usage: parsed) {
        for (const auto &[id, option, values]: usage.arguments) {
            if (option) continue;
            if (id == "tty") common.interface = x::app::Interface::Tty;
            else if (id == "gui") common.interface = x::app::Interface::Gui;
            else if (id == "web") common.interface = x::app::Interface::Web;
            else if (id == "json") common.json = true;
            else if (id == "doctor") common.doctor = true;
            else if (id == "version") common.version = true;
            else if (id == "completion" && !values.empty()) common.completion = values.front();
        }
    }
    return common;
}
