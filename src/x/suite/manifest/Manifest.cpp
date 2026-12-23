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
##  @file Manifest.cpp

File Description:
##  Manifest of an application (xsuite.toml)
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/suite/manifest/Manifest.hpp"
#include "x/app/settings/Document.hpp"
#include "x/suite/text.hpp"
#include <algorithm>
#include <array>

static constexpr std::string_view SERVICE_SUFFIX = ".service";
static constexpr std::string_view VERSION_SUFFIX = " --version";

// One word of a program, a package, a unit or a file: never a path, never an option
static bool is_word(std::string_view value)
{
    return x::suite::is_file_name(value) && value.find(' ') == std::string_view::npos;
}

static bool is_name(std::string_view value)
{
    static constexpr std::string_view allowed = "abcdefghijklmnopqrstuvwxyz0123456789-_";

    return is_word(value) && value.find_first_not_of(allowed) == std::string_view::npos;
}

static bool is_link(std::string_view value)
{
    return value.starts_with("https://") && value.size() > 8 && x::suite::is_line(value) && value.find(' ') == std::string_view::npos;
}

static bool is_inside(std::string_view value)
{
    const std::filesystem::path path(value);

    if (!x::suite::is_line(value) || path.has_root_path()) return false; // "/a" is relative on Windows
    return std::ranges::none_of(path, [](const std::filesystem::path& part) {return part == "..";});
}

static bool is_unit(std::string_view value)
{
    return value.ends_with(SERVICE_SUFFIX) && is_word(value.substr(0, value.size() - SERVICE_SUFFIX.size()));
}

static bool is_version_command(std::string_view value)
{
    return value.ends_with(VERSION_SUFFIX) && is_word(value.substr(0, value.size() - VERSION_SUFFIX.size()));
}

struct Field {
    std::string_view key;
    std::string x::suite::Manifest::* member;
    bool (*valid)(std::string_view);
    std::string_view expected;
    bool required;
};

static constexpr std::array<Field, 11> FIELDS = {{
    {"name", &x::suite::Manifest::name, is_name, "lower case letters, digits, '-' and '_'", true},
    {"summary", &x::suite::Manifest::summary, x::suite::is_line, "one line of text", true},
    {"repo", &x::suite::Manifest::repo, is_link, "an https link", true},
    {"docs", &x::suite::Manifest::docs, is_link, "an https link", false},
    {"changelog", &x::suite::Manifest::changelog, is_inside, "a file of the repository", false},
    {"packages.linux.universe", &x::suite::Manifest::universe, is_word, "a package name", false},
    {"packages.windows.asset", &x::suite::Manifest::windowsAsset, x::suite::is_file_name, "a file name", false},
    {"packages.android.asset", &x::suite::Manifest::androidAsset, x::suite::is_file_name, "a file name", false},
    {"status.version", &x::suite::Manifest::program, is_version_command, "\"<program> --version\"", false},
    {"status.service", &x::suite::Manifest::service, is_unit, "\"<name>.service\"", false},
    {"status.process", &x::suite::Manifest::process, is_word, "a program name", false},
}};

// Fills what is valid, lists the rest
static x::suite::Manifest collect(const x::app::Value& values, std::vector<std::string>& problems)
{
    x::suite::Manifest manifest;

    for (const Field& field: FIELDS) {
        const x::app::Value* value = x::app::find_key(values, field.key);
        const std::string key(field.key);

        if (value == nullptr) {
            if (field.required) problems.push_back(key + ": missing");
        } else if (!value->is_string() || !field.valid(value->get_ref<const std::string&>()))
            problems.push_back(key + ": expected " + std::string(field.expected));
        else
            manifest.*(field.member) = value->get<std::string>();
    }
    if (!manifest.program.empty()) manifest.program.resize(manifest.program.size() - VERSION_SUFFIX.size());
    if (!manifest.service.empty()) manifest.service.resize(manifest.service.size() - SERVICE_SUFFIX.size());

    // A manifest runs its own program only
    if (!manifest.program.empty() && manifest.program != manifest.name && manifest.program != manifest.process)
        problems.push_back("status.version: the program must be the name or status.process");
    return manifest;
}

std::vector<std::string> x::suite::check_manifest(const x::app::Value& values)
{
    std::vector<std::string> problems;

    (void)collect(values, problems);
    return problems;
}

x::suite::Manifest x::suite::read_manifest(const x::app::Value& values)
{
    std::vector<std::string> problems;
    const x::suite::Manifest manifest = collect(values, problems);
    std::string text;

    if (problems.empty()) return manifest;
    for (const std::string& problem: problems)
        text += (text.empty() ? "" : "; ") + problem;
    throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "manifest: " + text);
}

x::suite::Manifest x::suite::load_manifest(const std::filesystem::path& file)
{
    x::app::Document document(file, x::app::Format::Toml);

    if (!document.load())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, file.string() + ": no such file");
    return x::suite::read_manifest(document.values());
}
