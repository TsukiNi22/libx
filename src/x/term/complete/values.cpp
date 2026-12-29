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
##  @file values.cpp

File Description:
##  Values of a kind of argument, read from the computer without running a program
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/complete/suggest.hpp"
#include "x/app/environment.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <array>
#include <set>
#ifndef _WIN32
    #include <unistd.h>
    extern char** environ;
#endif

//----------------------------------------------------------------//
/* DEFINE */
static constexpr std::size_t MOST = 4096; // values of one answer
#ifdef _WIN32
    static constexpr char PATH_SEPARATOR = ';';
#else
    static constexpr char PATH_SEPARATOR = ':';
#endif
static constexpr std::array<std::string_view, 16> SIGNALS = {"HUP", "INT", "QUIT", "ILL", "ABRT", "FPE", "KILL", "SEGV",
    "PIPE", "ALRM", "TERM", "USR1", "USR2", "CONT", "STOP", "TSTP"};

//----------------------------------------------------------------//
/* TYPEDEF */
using Found = std::set<std::string, std::less<>>;

//----------------------------------------------------------------//
/* FUNCTION */
static void keep(Found& found, std::string value, std::string_view typed)
{
    if (found.size() < MOST && !value.empty() && value.starts_with(typed)) found.insert(std::move(value));
}

_nodiscard static std::string home_folder(void)
{
    const x::app::Environment environment = x::app::process_environment();

    return environment("HOME").value_or(environment("USERPROFILE").value_or(""));
}

// The files of the folder of `typed`, written the way it was typed
static void files(Found& found, std::string_view typed, const std::filesystem::path& folder, const bool folders_only)
{
    const std::size_t slash = typed.rfind('/');
    const std::string before(slash == std::string_view::npos ? std::string_view() : typed.substr(0, slash + 1));
    const std::string_view name = typed.substr(before.size());
    std::string where = before;
    std::error_code error;

    if (where.starts_with("~/")) where.replace(0, 1, home_folder());
    else if (where.starts_with("$HOME/")) where.replace(0, 5, home_folder());

    std::filesystem::path looked = where.empty() ? std::filesystem::path(".") : std::filesystem::path(where);

    if (looked.is_relative() && !folder.empty()) looked = folder / looked;
    for (std::filesystem::directory_iterator it(looked, std::filesystem::directory_options::skip_permission_denied, error), end;
            !error && it != end && found.size() < MOST; it.increment(error)) {
        const std::string entry = it->path().filename().string();
        std::error_code unreadable;
        const bool is_folder = it->is_directory(unreadable);

        if (!entry.starts_with(name) || (entry.starts_with('.') && !name.starts_with('.'))) continue;
        if (folders_only && !is_folder) continue;
        found.insert(before + entry + (is_folder ? "/" : ""));
    }
}

static void commands(Found& found, std::string_view typed)
{
    std::istringstream path(x::app::process_environment()("PATH").value_or(""));

    for (std::string folder; std::getline(path, folder, PATH_SEPARATOR);) {
        std::error_code error;

        for (std::filesystem::directory_iterator it(folder, std::filesystem::directory_options::skip_permission_denied, error), end;
                !error && it != end; it.increment(error)) {
            std::error_code unreadable;

            if (!it->is_regular_file(unreadable)) continue;
            #ifdef _WIN32
                const std::string extension = it->path().extension().string();

                if (extension == ".exe" || extension == ".bat" || extension == ".cmd")
                    keep(found, it->path().stem().string(), typed);
            #else
                if (::access(it->path().c_str(), X_OK) == 0) keep(found, it->path().filename().string(), typed);
            #endif
        }
    }
}

// The first word of each line, before `separator`
static void first_fields(Found& found, const std::filesystem::path& file, const char separator, std::string_view typed)
{
    std::ifstream stream(file);

    for (std::string line; std::getline(stream, line);)
        if (!line.starts_with('#')) keep(found, line.substr(0, line.find(separator)), typed);
}

static void hosts(Found& found, std::string_view typed)
{
    for (const std::filesystem::path& file: {std::filesystem::path("/etc/hosts"),
            std::filesystem::path(home_folder()) / ".ssh" / "config"}) {
        const bool config = file.filename() == "config";
        std::ifstream stream(file);

        for (std::string line; std::getline(stream, line);) {
            std::istringstream words(line.substr(0, line.find('#')));
            std::string first;

            // "Host a b" of ssh, "address name name" of hosts: every word after the first
            if (!(words >> first) || (config && first != "Host")) continue;
            for (std::string word; words >> word;)
                if (word.find_first_of("*?!") == std::string::npos) keep(found, word, typed);
        }
    }
}

// "name,name,address key ..." of ssh. The hashed and marked lines are left
static void known_hosts(Found& found, std::string_view typed)
{
    std::ifstream stream(std::filesystem::path(home_folder()) / ".ssh" / "known_hosts");

    for (std::string line; std::getline(stream, line);) {
        if (line.empty() || line.starts_with('#') || line.starts_with('|') || line.starts_with('@')) continue;
        std::istringstream names(line.substr(0, line.find(' ')));

        for (std::string name; std::getline(names, name, ',');)
            if (name.find_first_of("*?![") == std::string::npos) keep(found, name, typed);
    }
}

static void entries(Found& found, const std::filesystem::path& folder, std::string_view typed)
{
    std::error_code error;

    for (std::filesystem::directory_iterator it(folder, error), end; !error && it != end; it.increment(error))
        keep(found, it->path().filename().string(), typed);
}

static void branches(Found& found, std::string_view typed, const std::filesystem::path& folder)
{
    std::error_code error;
    std::filesystem::path at = folder.empty() ? std::filesystem::current_path(error) : folder;

    while (!at.empty() && !std::filesystem::is_directory(at / ".git", error)) {
        if (at == at.parent_path()) return;
        at = at.parent_path();
    }

    const std::filesystem::path heads = at / ".git" / "refs" / "heads";

    for (std::filesystem::recursive_directory_iterator it(heads, error), end; !error && it != end; it.increment(error)) {
        std::error_code unreadable;

        if (it->is_regular_file(unreadable)) keep(found, it->path().lexically_relative(heads).generic_string(), typed);
    }

    std::ifstream packed(at / ".git" / "packed-refs");

    for (std::string line; std::getline(packed, line);) {
        const std::size_t name = line.find(" refs/heads/");

        if (name != std::string::npos) keep(found, line.substr(name + 12), typed);
    }
}

std::vector<std::string> x::term::live_values(const x::term::ArgKind kind, std::string_view typed,
    const std::filesystem::path& folder)
{
    Found found;

    switch (kind) {
        case x::term::ArgKind::File: files(found, typed, folder, false); break;
        case x::term::ArgKind::Folder: files(found, typed, folder, true); break;
        case x::term::ArgKind::Command: commands(found, typed); break;
        case x::term::ArgKind::User: first_fields(found, "/etc/passwd", ':', typed); break;
        case x::term::ArgKind::Group: first_fields(found, "/etc/group", ':', typed); break;
        case x::term::ArgKind::Host:
            hosts(found, typed);
            known_hosts(found, typed);
            break;
        case x::term::ArgKind::Interface: entries(found, "/sys/class/net", typed); break;
        case x::term::ArgKind::Branch: branches(found, typed, folder); break;
        case x::term::ArgKind::Pid:
            entries(found, "/proc", typed);
            std::erase_if(found, [](const std::string& name) {return name.find_first_not_of("0123456789") != std::string::npos;});
            break;
        case x::term::ArgKind::Service:
            for (const char* units: {"/etc/systemd/system", "/run/systemd/system", "/usr/lib/systemd/system", "/lib/systemd/system"})
                entries(found, units, typed);
            std::erase_if(found, [](const std::string& name) {return name.ends_with(".wants") || name.ends_with(".d") || name.ends_with(".requires");});
            break;
        case x::term::ArgKind::Device: {
            std::ifstream partitions("/proc/partitions");

            for (std::string line; std::getline(partitions, line);) {
                std::istringstream words(line);
                std::string major;
                std::string minor;
                std::string blocks;
                std::string name;

                if (words >> major >> minor >> blocks >> name && name != "name") keep(found, "/dev/" + name, typed);
            }
            break;
        }
        case x::term::ArgKind::Signal:
            for (const std::string_view signal: SIGNALS)
                keep(found, std::string(signal), typed);
            break;
        case x::term::ArgKind::Variable: {
            #ifdef _WIN32
                char** variables = _environ;
            #else
                char** variables = environ;
            #endif

            for (; variables != nullptr && *variables != nullptr; variables++) {
                const std::string_view entry(*variables);

                keep(found, std::string(entry.substr(0, entry.find('='))), typed);
            }
            break;
        }
        default: break; // text, numbers, packages: nothing is read
    }
    return {found.begin(), found.end()};
}
