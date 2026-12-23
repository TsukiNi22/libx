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
##  @file profile.cpp

File Description:
##  Profile of one run (preferences, port Firefox writes in it) and the Firefox started on it
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/testkit/web/process.hpp"
#include <charconv>
#include <fstream>
#include <format>
#include <random>

x::testkit::Profile::Profile(const x::testkit::BrowserOptions& options)
{
    std::random_device random;
    std::error_code error;

    this->_folder = std::filesystem::temp_directory_path() / std::format("x-testkit-firefox-{:08x}{:08x}", random(), random());
    if (!std::filesystem::create_directory(this->_folder, error))
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "Browser: no profile folder: " + this->_folder.string());

    std::ofstream preferences(this->_folder / "user.js");
    preferences << "user_pref(\"marionette.port\", 0);\n" // any free one
        << std::format("user_pref(\"ui.systemUsesDarkTheme\", {});\n", options.dark ? 1 : 0)
        << std::format("user_pref(\"layout.css.prefers-color-scheme.content-override\", {});\n", options.dark ? 0 : 1)
        // Nothing asked, nothing sent over the network
        << "user_pref(\"browser.shell.checkDefaultBrowser\", false);\n"
        << "user_pref(\"browser.startup.homepage_override.mstone\", \"ignore\");\n"
        << "user_pref(\"datareporting.policy.dataSubmissionEnabled\", false);\n"
        << "user_pref(\"toolkit.telemetry.reportingpolicy.firstRun\", false);\n"
        << "user_pref(\"network.captive-portal-service.enabled\", false);\n"
        << "user_pref(\"app.normandy.enabled\", false);\n"
        << "user_pref(\"app.update.disabledForTesting\", true);\n";
    preferences.close();
    if (!preferences) {
        std::filesystem::remove_all(this->_folder, error);
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, "Browser: no profile: " + this->_folder.string());
    }
}

x::testkit::Profile::~Profile()
{
    std::error_code error;

    std::filesystem::remove_all(this->_folder, error);
}

std::uint16_t x::testkit::Profile::port(void) const
{
    std::ifstream file(this->_folder / "MarionetteActivePort");
    std::string text;
    std::uint16_t port = 0;

    if (!std::getline(file, text)) return 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), port);
    return error == std::errc{} ? port : 0;
}

static std::vector<std::string> arguments_of(const x::testkit::BrowserOptions& options, const std::filesystem::path& profile)
{
    std::vector<std::string> arguments{"--marionette", "--no-remote", "--profile", profile.string()};

    if (options.headless) arguments.emplace_back("--headless");
    return arguments;
}

x::testkit::BrowserProcess::BrowserProcess(const x::testkit::BrowserOptions& options, const std::filesystem::path& program)
: profile{options}, process{program, arguments_of(options, this->profile.folder())}
{ /* Nothing */ }
