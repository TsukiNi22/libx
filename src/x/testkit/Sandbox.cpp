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
##  @file Sandbox.cpp

File Description:
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/testkit/Sandbox.hpp"
#include <system_error>
#include <chrono>

x::testkit::Sandbox::Sandbox(void)
{
    const std::filesystem::path base = std::filesystem::temp_directory_path();
    const long long stamp = std::chrono::steady_clock::now().time_since_epoch().count();

    for (int attempt = 0; this->_root.empty(); ++attempt) {
        const std::filesystem::path candidate = base / ("xtest-" + std::to_string(x::app::platform::process_id()) + "-" + std::to_string(stamp + attempt));
        std::error_code error;
        if (std::filesystem::create_directory(candidate, error)) this->_root = candidate;
        else if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, candidate.string() + ": " + error.message());
    }

    this->set("HOME", this->path("home").string());
    this->set("USERPROFILE", this->path("home").string());
    this->set("LOCALAPPDATA", this->path("local").string());
    this->set("APPDATA", this->path("roaming").string());
    this->set("XDG_CONFIG_HOME", this->path("home/.config").string());
    this->set("XDG_DATA_HOME", this->path("home/.local/share").string());
    this->set("XDG_STATE_HOME", this->path("home/.local/state").string());
    this->set("XDG_CACHE_HOME", this->path("home/.cache").string());
    this->set("XDG_RUNTIME_DIR", this->path("runtime").string());
    std::filesystem::create_directories(this->path("home"));
    std::filesystem::create_directories(this->path("runtime"));
}

x::testkit::Sandbox::~Sandbox()
{
    std::error_code error;

    for (auto it = this->_saved.rbegin(); it != this->_saved.rend(); ++it)
        x::app::platform::set_environment(it->first, it->second);
    (void)std::filesystem::remove_all(this->_root, error);
}

void x::testkit::Sandbox::remember_(const std::string& name)
{
    const std::optional<std::filesystem::path> value = x::app::platform::environment_path(name);

    this->_saved.emplace_back(name, value.has_value() ? std::optional<std::string>(value->string()) : std::nullopt);
}

void x::testkit::Sandbox::set(const std::string& name, const std::string& value)
{
    this->remember_(name);
    x::app::platform::set_environment(name, value);
}

void x::testkit::Sandbox::unset(const std::string& name)
{
    this->remember_(name);
    x::app::platform::set_environment(name, std::nullopt);
}
