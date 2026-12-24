/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file Privilege.cpp

File Description:
##  One shown action run as root or administrator
\**************************************************************/

#define _Attribute
#define _Exception
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/app/privilege/Privilege.hpp"
#include "x/app/platform/privilege.hpp"
#include "x/app/platform/system.hpp"
#include "x/app/process/Command.hpp"
#include "x/app/platform/child.hpp"
#include "x/app/doctor/Doctor.hpp"
#include "x/app/system.hpp"
#include <filesystem>
#include <functional>
#include <algorithm>
#include <cstdio>
#include <random>
#include <array>

static constexpr std::size_t KEPT_OUTPUT = 64 * 1024;
static constexpr std::size_t PASSWORD_LIMIT = 4096; // held by a pipe: written at once
static constexpr std::chrono::seconds PROMPT_WAIT(60); // over it, sudo needs no password (longer than a fingerprint reader waits)

//----------------------------------------------------------------//
/* STRUCT */

// What one run of sudo gave
struct SudoRun {
    x::app::PrivilegedResult result;
    int prompts = 0; // times the password was asked
    bool given = true; // false: the application gave none
};

// The program is ended when an exception leaves its run
struct Running {
    x::app::platform::Child child;
    bool reaped = false;

    ~Running()
    {
        if (!this->reaped) x::app::platform::kill_child(this->child);
        x::app::platform::release_child(this->child);
    }
};

//----------------------------------------------------------------//
/* FUNCTION */

static std::string absolute_program(const std::string& program)
{
    if (std::filesystem::path(program).is_absolute()) return program;

    const std::optional<std::filesystem::path> found = x::app::find_program(program);
    if (!found.has_value())
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "program not found: " + program);
    return std::filesystem::absolute(*found).string();
}

// The tool of elevation: the one the application gave, checked, else the one of the PATH
static std::string elevation_tool(const std::string& name, const std::filesystem::path& given)
{
    return given.empty() ? absolute_program(name) : x::app::platform::trusted_program(given).string();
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

// Whole lines of `pending` (all of it when `last`) kept and given to `line`
static void keep(std::string& kept, std::string& pending, const x::app::OutputLine& line, const bool last)
{
    const std::size_t end = last || pending.size() > KEPT_OUTPUT ? pending.size() : pending.rfind('\n') + 1; // npos + 1: 0
    std::string whole = pending.substr(0, end);

    pending.erase(0, end);
    kept += whole;
    if (kept.size() > KEPT_OUTPUT) kept.erase(0, kept.size() - KEPT_OUTPUT);
    tell_lines(whole, line);
    if (!whole.empty() && line) line(whole);
}

// The password and the end of its line, straight from the pages of the secret
static void answer(const int to, const x::app::Secret& password)
{
    for (std::string_view text: {password.view(), std::string_view("\n")}) {
        while (!text.empty()) {
            const long written = static_cast<long>(utils::platform::write(to, text.data(), text.size()));
            if (written <= 0) return; // sudo ended: its output tells why
            text.remove_prefix(static_cast<std::size_t>(written));
        }
    }
}

// The password is written when sudo shows the marker asked as its prompt, then the input ends
static SudoRun sudo_run(const std::vector<std::string>& command, const std::string& marker, const x::app::ElevationOptions& options, const int attempt, const x::app::OutputLine& line)
{
    utils::encapsulation::Pipe input = x::app::platform::new_pipe(); // its read end held until answered: no SIGPIPE
    utils::encapsulation::Pipe output = x::app::platform::new_pipe();
    const x::app::OutputLine silent; // once refused: what sudo says of the closed input is not of the action
    Running running = {x::app::platform::start_child(command.front(), {command.begin() + 1, command.end()},
        {input.getRead(), output.getWrite(), output.getWrite()}, {})};
    const std::chrono::steady_clock::time_point deadline = std::chrono::steady_clock::now() + PROMPT_WAIT;
    std::array<char, 4096> buffer;
    std::string pending;
    SudoRun run;

    output.closeWrite();
    while (true) {
        // No prompt (NOPASSWD): the action doesn't wait for an input that never comes
        if (run.prompts == 0 && std::chrono::steady_clock::now() >= deadline) input.close();
        if (!x::app::platform::readable(output.getRead(), std::chrono::seconds(1))) continue;

        const long size = static_cast<long>(utils::platform::read(output.getRead(), buffer.data(), buffer.size()));
        if (size <= 0) break;
        pending.append(buffer.data(), static_cast<std::size_t>(size));
        for (std::size_t found = pending.find(marker); found != std::string::npos; found = pending.find(marker)) {
            pending.erase(found, marker.size());
            if (++run.prompts == 2) { // what was said before this second prompt is told, however it was read
                std::string before = pending.substr(0, found);
                pending.erase(0, found);
                keep(run.result.output, before, line, true);
            }
            if (run.prompts > 1 || input.getWrite() < 0) continue;

            const std::optional<x::app::Secret> password = options.password(attempt);
            run.given = password.has_value();
            if (run.given) {
                if (password->size() > PASSWORD_LIMIT || password->view().find_first_of("\r\n") != std::string_view::npos)
                    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "not a password sudo can read");
                answer(input.getWrite(), *password);
            }
            input.close();
        }
        keep(run.result.output, pending, run.prompts > 1 ? silent : line, false);
    }
    keep(run.result.output, pending, run.prompts > 1 ? silent : line, true);

    const utils::encapsulation::Status status = x::app::platform::wait_child(running.child);
    running.reaped = true;
    run.result.code = status.exited ? status.code : -1;
    return run;
}

// Asked again after the first answer, or said by sudo itself (one try only in its configuration)
static bool wrong_password(const SudoRun& run)
{
    if (run.result.code != 1 || run.prompts == 0) return false;
    if (run.prompts > 1) return true;
    return run.result.output.find("sudo: 1 incorrect password attempt") != std::string::npos
        || run.result.output.find("sudo: 1 incorrect authentication attempt") != std::string::npos;
}

bool x::app::is_elevated(void) // xstyle: ignore CPP-SINGLE-STATEMENT (platform call of a private header)
{
    return x::app::platform::elevated();
}

std::optional<x::app::Elevation> x::app::find_elevation(void) // xstyle: ignore CPP-SINGLE-STATEMENT (platform call of a private header)
{
    return x::app::platform::elevation();
}

std::vector<std::string> x::app::privileged_command(const std::vector<std::string>& action, const x::app::Elevation elevation,
    const x::app::ElevationOptions& tools)
{
    std::vector<std::string> command;

    check_words(action);
    switch (elevation) {
        case x::app::Elevation::Askpass: command = {elevation_tool("sudo", tools.sudo), "-A", "--"}; break;
        case x::app::Elevation::Pkexec:  command = {elevation_tool("pkexec", tools.pkexec)}; break;
        case x::app::Elevation::Sudo:    command = {elevation_tool("sudo", tools.sudo), "--"}; break;
        case x::app::Elevation::SudoNoPrompt: command = {elevation_tool("sudo", tools.sudo), "-n", "--"}; break;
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
    return x::app::run_privileged(action, elevation, x::app::ElevationOptions{}, line);
}

x::app::PrivilegedResult x::app::run_privileged(const std::vector<std::string>& action, const x::app::Elevation elevation,
    const x::app::ElevationOptions& tools, const x::app::OutputLine& line)
{
    const std::vector<std::string> command = x::app::privileged_command(action, elevation, tools);

    if (elevation == x::app::Elevation::Uac) return x::app::platform::run_uac(command);

    x::app::PrivilegedResult result = capture(command, line);
    if (elevation == x::app::Elevation::Pkexec)
        result.refused = result.code == 126 || result.code == 127;
    else if (elevation != x::app::Elevation::None)
        result.refused = result.code == 1 && result.output.find("sudo: ") != std::string::npos && result.output.find("password") != std::string::npos;
    return result;
}

x::app::PrivilegedResult x::app::run_privileged(const std::vector<std::string>& action, const x::app::ElevationOptions& options, const x::app::OutputLine& line)
{
    if (x::app::is_elevated()) return x::app::run_privileged(action, x::app::Elevation::None, line);
    if (x::app::find_elevation() == x::app::Elevation::Uac) return x::app::run_privileged(action, x::app::Elevation::Uac, line);
    if (!options.password)
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "no password to give to sudo");

    std::vector<std::string> command = x::app::privileged_command(action, x::app::Elevation::Sudo, options);
    // A prompt no program writes by chance
    const std::string marker = "x-password:" + std::to_string(x::app::process_id()) + ":" + std::to_string(std::random_device{}()) + ":";
    x::app::PrivilegedResult result;

    // -S: read on its standard input, -k: a remembered one is not used, the prompt is then certain
    command.insert(command.begin() + 1, {"-S", "-k", "-p", marker});
    for (int attempt = 0; attempt < options.attempts; ++attempt) {
        SudoRun run = sudo_run(command, marker, options, attempt, line);
        const bool wrong = wrong_password(run);
        result = std::move(run.result);
        if (run.given && !wrong) return result;
        if (!run.given) break;
    }
    result.refused = true;
    return result;
}
