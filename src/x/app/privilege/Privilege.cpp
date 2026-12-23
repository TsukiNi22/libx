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
##  @file Privilege.cpp

File Description:
##  One shown action run as root or administrator
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/privilege/Privilege.hpp"
#include "x/app/platform/privilege.hpp"
#include "x/app/process/Command.hpp"
#include "x/app/doctor/Doctor.hpp"
#include <filesystem>
#include <functional>
#include <algorithm>
#include <cstdio>

static constexpr std::size_t KEPT_OUTPUT = 64 * 1024;

static std::string absolute_program(const std::string& program)
{
    if (std::filesystem::path(program).is_absolute()) return program;

    const std::optional<std::filesystem::path> found = x::app::find_program(program);
    if (!found.has_value())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "program not found: " + program);
    return std::filesystem::absolute(*found).string();
}

// A hidden line break or escape sequence would show another command than the one run
static void check_words(const std::vector<std::string>& words)
{
    const std::function<bool(const char)> control = [](const char c) {return (c >= 0 && c < ' ') || c == 127;};

    if (words.empty() || words.front().empty())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no command to run as root");
    for (const std::string& word: words)
        if (std::ranges::any_of(word, control))
            throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "control character in a command");
}

// The whole lines of `pending` are given to `line`, the rest stays
static void tell_lines(std::string& pending, const x::app::OutputLine& line)
{
    std::size_t start = 0;

    for (std::size_t end = pending.find('\n'); end != std::string::npos; end = pending.find('\n', start)) {
        if (line) line(std::string_view(pending).substr(start, end - start));
        start = end + 1;
    }
    pending.erase(0, start);
}

// Standard and error outputs together, read until the program closes them
static x::app::PrivilegedResult capture(const std::vector<std::string>& command, const x::app::OutputLine& line)
{
    x::app::Command program(command.front(), {command.begin() + 1, command.end()});
    x::app::PrivilegedResult result;
    std::string chunk;
    std::string pending;
    bool open = true;

    while (open) {
        open = program.read(chunk, std::chrono::seconds(1));
        pending += chunk;
        result.output += chunk;
        chunk.clear();
        if (result.output.size() > KEPT_OUTPUT) result.output.erase(0, result.output.size() - KEPT_OUTPUT);
        tell_lines(pending, line);
    }
    if (!pending.empty() && line) line(pending);

    result.code = program.wait();
    return result;
}

bool x::app::is_elevated(void) // xstyle: ignore CPP-SINGLE-STATEMENT (platform call of a private header)
{
    return x::app::platform::elevated();
}

std::optional<x::app::Elevation> x::app::find_elevation(void) // xstyle: ignore CPP-SINGLE-STATEMENT (platform call of a private header)
{
    return x::app::platform::elevation();
}

std::vector<std::string> x::app::privileged_command(const std::vector<std::string>& action, const x::app::Elevation elevation)
{
    std::vector<std::string> command;

    check_words(action);
    switch (elevation) {
        case x::app::Elevation::Askpass: command = {absolute_program("sudo"), "-A", "--"}; break;
        case x::app::Elevation::Pkexec:  command = {absolute_program("pkexec")}; break;
        case x::app::Elevation::Sudo:    command = {absolute_program("sudo"), "--"}; break;
        case x::app::Elevation::SudoNoPrompt: command = {absolute_program("sudo"), "-n", "--"}; break;
        default:                         break;
    }
    command.push_back(absolute_program(action.front()));
    command.insert(command.end(), action.begin() + 1, action.end());
    return command;
}

std::string x::app::shown_command(const std::vector<std::string>& command)
{
    static constexpr std::string_view plain = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_./=:,+@%\\";
    std::string line;

    for (const std::string& word: command) {
        if (!line.empty()) line += ' ';
        if (!word.empty() && word.find_first_not_of(plain) == std::string::npos) {
            line += word;
            continue;
        }
        line += '\'';
        for (const char c: word) {
            if (c == '\'') line += "'\\''";
            else line += c;
        }
        line += '\'';
    }
    return line;
}

x::app::PrivilegedResult x::app::run_privileged(const std::vector<std::string>& action, const x::app::Elevation elevation, const x::app::OutputLine& line)
{
    const std::vector<std::string> command = x::app::privileged_command(action, elevation);

    if (elevation == x::app::Elevation::Uac) return x::app::platform::run_uac(command);

    x::app::PrivilegedResult result = capture(command, line);
    if (elevation == x::app::Elevation::Pkexec)
        result.refused = result.code == 126 || result.code == 127;
    else if (elevation != x::app::Elevation::None)
        result.refused = result.code == 1 && result.output.find("sudo: ") != std::string::npos && result.output.find("password") != std::string::npos;
    return result;
}
