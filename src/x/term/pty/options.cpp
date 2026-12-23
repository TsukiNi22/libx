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
##  @file options.cpp

File Description:
##  Command, folder and environment of a pseudo terminal
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/pty/options.hpp"
#include <algorithm>

static constexpr int SIZE_LIMIT = 1000;

std::map<std::string, std::string> x::term::platform::child_environment(const std::vector<std::string>& current, const x::term::PtyOptions& options)
{
    std::map<std::string, std::string> environment;

    for (const std::string& entry: current) {
        // From the second character: Windows keeps hidden variables named "=C:"
        const std::size_t equal = entry.find('=', 1);

        if (equal != std::string::npos) environment[entry.substr(0, equal)] = entry.substr(equal + 1);
    }

    // The size of the terminal this process runs in is not the one of the new terminal
    environment.erase("COLUMNS");
    environment.erase("LINES");
    environment["TERM"] = "xterm-256color";
    environment["COLORTERM"] = "truecolor";
    if (!environment.contains("LANG") && !environment.contains("LC_ALL") && !environment.contains("LC_CTYPE"))
        environment["LANG"] = "C.UTF-8";

    for (const auto &[name, value]: options.environment) {
        if (value) environment[name] = *value;
        else environment.erase(name);
    }
    return environment;
}

x::term::Size x::term::platform::clamp_size(const x::term::Size size)
{
    return {std::clamp(size.cols, 2, SIZE_LIMIT), std::clamp(size.rows, 1, SIZE_LIMIT)};
}
