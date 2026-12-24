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
##  @file launch.cpp

File Description:
##  Finding a browser, its private profile and the port it chose
\**************************************************************/

#define _Exception
#define _Attribute
#include <utils/utils.hpp>

#include "x/app/settings/Document.hpp"
#include "x/eyes/browser/launch.hpp"
#include "x/app/doctor/Doctor.hpp"
#include "x/app/process/list.hpp"
#include "x/app/paths/files.hpp"
#include <system_error>
#include <fstream>

//----------------------------------------------------------------//
/* DEFINE */
#define X_EYES_FIREFOX_PORT "WebDriverBiDiServer.json"
#define X_EYES_CHROMIUM_PORT "DevToolsActivePort"
#define X_EYES_MARKER "// Written by libx x::eyes, rewritten at each start"

_nodiscard static std::string utf8(const std::filesystem::path& path)
{
    const std::u8string text = path.u8string();

    return std::string{text.begin(), text.end()};
}

// A browser still holds the profile: its lock names a living process
_nodiscard static bool held_by_process(const std::filesystem::path& lock, const std::filesystem::path& profile)
{
    std::error_code code;
    const std::string target = utf8(std::filesystem::read_symlink(lock, code));
    const std::size_t separator = target.find_last_of("+-:");

    if (code || separator == std::string::npos) return false;

    long long pid = 0;

    for (const char digit: target.substr(separator + 1)) {
        if (digit < '0' || digit > '9' || pid > 100000000) return false;
        pid = pid * 10 + (digit - '0');
    }
    for (const x::app::ProcessInfo& process: x::app::processes()) {
        if (process.pid != pid) continue;
        return process.name.find("firefox") != std::string::npos || process.name.find("chrom") != std::string::npos
            || process.name.find("edge") != std::string::npos || process.command.find(utf8(profile)) != std::string::npos;
    }
    return false;
}

// false: the lock is held, the profile is in use
_nodiscard static bool remove_lock(const x::eyes::BrowserKind kind, const std::filesystem::path& profile)
{
    const bool firefox = kind == x::eyes::BrowserKind::Firefox;
    // Linux: a link naming its process. Windows: a file the running browser holds open, its removal fails
    const std::filesystem::path link = profile / (firefox ? "lock" : "SingletonLock");
    const std::filesystem::path file = profile / (firefox ? "parent.lock" : "lockfile");
    std::error_code code;

    if (std::filesystem::is_symlink(link, code)) {
        if (held_by_process(link, profile)) return false;
        std::filesystem::remove(link, code);
        if (!firefox) {
            std::filesystem::remove(profile / "SingletonSocket", code);
            std::filesystem::remove(profile / "SingletonCookie", code);
        }
    }
    if (std::filesystem::exists(file, code)) {
        std::filesystem::remove(file, code);
        if (code) return false;
    }
    return true;
}

static void write_preferences(const x::eyes::BrowserKind kind, const std::filesystem::path& profile, const std::filesystem::path& downloads)
{
    if (kind == x::eyes::BrowserKind::Firefox) {
        const std::filesystem::path file = profile / "user.js";
        const std::optional<std::string> previous = x::app::read_file(file);

        // One of the user is left as it is
        if (previous && !previous->starts_with(X_EYES_MARKER)) return;
        x::app::write_file(file, std::string{X_EYES_MARKER} + "\n"
            "user_pref(\"browser.shell.checkDefaultBrowser\", false);\n"
            "user_pref(\"browser.aboutwelcome.enabled\", false);\n"
            "user_pref(\"datareporting.policy.dataSubmissionEnabled\", false);\n"
            "user_pref(\"signon.rememberSignons\", false);\n"
            "user_pref(\"extensions.formautofill.creditCards.enabled\", false);\n"
            "user_pref(\"browser.download.folderList\", 2);\n"
            "user_pref(\"browser.download.useDownloadDir\", true);\n"
            "user_pref(\"browser.download.dir\", " + x::app::Value(utf8(downloads)).dump() + ");\n");
        return;
    }

    const std::filesystem::path file = profile / "Default" / "Preferences";
    std::error_code code;

    // Chromium keeps its own there once run
    if (std::filesystem::exists(file, code)) return;
    x::app::make_private_folder(profile / "Default");

    const x::app::Value preferences = {
        {"credentials_enable_service", false},
        {"profile", {{"password_manager_enabled", false}}},
        {"autofill", {{"credit_card_enabled", false}}},
        {"download", {{"default_directory", utf8(downloads)}, {"prompt_for_download", false}}},
    };

    x::app::write_file(file, preferences.dump());
}

std::optional<std::filesystem::path> x::eyes::find_browser(const x::eyes::BrowserKind kind, const std::filesystem::path& program,
    const x::app::Environment& environment)
{
    std::error_code code;

    if (!program.empty()) {
        if (std::filesystem::exists(program, code)) return program;
        return x::app::find_program(utf8(program));
    }

    const bool firefox = kind == x::eyes::BrowserKind::Firefox;
    const std::vector<std::string> names = firefox ? std::vector<std::string>{"firefox", "firefox-esr"}
        : std::vector<std::string>{"chromium", "chromium-browser", "google-chrome", "google-chrome-stable", "microsoft-edge", "msedge"};
    // Windows: not in the PATH
    const std::vector<std::string> installed = firefox ? std::vector<std::string>{"Mozilla Firefox/firefox.exe"}
        : std::vector<std::string>{"Chromium/Application/chrome.exe", "Google/Chrome/Application/chrome.exe",
            "Microsoft/Edge/Application/msedge.exe"};

    for (const std::string& name: names) {
        if (const std::optional<std::filesystem::path> found = x::app::find_program(name)) return found;
    }
    for (const char* variable: {"ProgramFiles", "ProgramFiles(x86)", "LOCALAPPDATA"}) {
        const std::optional<std::string> folder = environment(variable);

        if (!folder) continue;
        for (const std::string& relative: installed) {
            const std::filesystem::path candidate = std::filesystem::path{*folder} / relative;

            if (std::filesystem::exists(candidate, code)) return candidate;
        }
    }
    return std::nullopt;
}

bool x::eyes::prepare_profile(const x::eyes::BrowserKind kind, const std::filesystem::path& profile, const std::filesystem::path& downloads,
    std::string& error)
{
    std::error_code code;

    try {
        x::app::make_private_folder(profile);
        std::filesystem::create_directories(downloads, code);
        if (code) {
            error = "The downloads folder cannot be made";
            return false;
        }
        if (!remove_lock(kind, profile)) {
            error = "The profile is used by a running browser";
            return false;
        }
        // Of a previous run
        std::filesystem::remove(profile / X_EYES_FIREFOX_PORT, code);
        std::filesystem::remove(profile / X_EYES_CHROMIUM_PORT, code);
        write_preferences(kind, profile, downloads);
    } catch (const utils::exception::IException& failure) {
        error = failure.what();
        return false;
    }
    return true;
}

std::vector<std::string> x::eyes::browser_arguments(const x::eyes::BrowserKind kind, const std::filesystem::path& profile,
    const bool hidden, const bool fresh)
{
    std::vector<std::string> arguments;

    if (kind == x::eyes::BrowserKind::Firefox) {
        arguments = {"--remote-debugging-port=0", "--no-remote", "-profile", utf8(profile)};
        if (hidden) arguments.emplace_back("--headless");
    } else {
        arguments = {"--remote-debugging-port=0", "--remote-debugging-address=127.0.0.1", "--user-data-dir=" + utf8(profile),
            "--no-first-run", "--no-default-browser-check"};
        if (hidden) arguments.emplace_back("--headless=new");
        // A profile thrown away asks nothing to the keyring of the user
        if (fresh) arguments.emplace_back("--password-store=basic");
    }
    arguments.emplace_back("about:blank");
    return arguments;
}

std::optional<x::eyes::Endpoint> x::eyes::read_endpoint(const x::eyes::BrowserKind kind, const std::filesystem::path& profile)
{
    const bool firefox = kind == x::eyes::BrowserKind::Firefox;
    std::ifstream file{profile / (firefox ? X_EYES_FIREFOX_PORT : X_EYES_CHROMIUM_PORT)};
    long port = 0;
    x::eyes::Endpoint endpoint;

    if (!file) return std::nullopt;
    if (firefox) {
        const x::app::Value content = x::app::Value::parse(file, nullptr, false);

        if (!content.is_object() || !content.contains("ws_port") || !content["ws_port"].is_number_integer()) return std::nullopt;
        port = content["ws_port"].get<long>();
        endpoint.path = "/session";
    } else {
        if (!(file >> port >> endpoint.path) || !endpoint.path.starts_with("/devtools/")) return std::nullopt;
    }
    if (port <= 0 || port > 65535) return std::nullopt;
    endpoint.port = static_cast<std::uint16_t>(port);
    return endpoint;
}
