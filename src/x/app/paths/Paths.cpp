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
##  @file Paths.cpp

File Description:
##  Folders of a program: config, data, cache, runtime
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/app/paths/Paths.hpp"
#include <cctype>

static std::string prefix_of(const std::string& app)
{
    std::string prefix;

    for (const char c: app)
        prefix += std::isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(std::toupper(static_cast<unsigned char>(c))) : '_';
    return prefix;
}

// <PREFIX>_<KIND>_DIR, else <PREFIX>_HOME/<sub>, else the folder of the system
static std::filesystem::path find_folder(const std::string& app, const std::string& prefix, const x::app::platform::Folder folder, const std::string& kind, const std::string& sub)
{
    const std::optional<std::filesystem::path> one = x::app::platform::environment_path(prefix + "_" + kind + "_DIR");
    if (one.has_value()) return *one;

    const std::optional<std::filesystem::path> root = x::app::platform::environment_path(prefix + "_HOME");
    if (root.has_value()) return *root / sub;

    return x::app::platform::system_folder(folder, app);
}

x::app::Paths::Paths(std::string app)
: _app{std::move(app)}, _prefix{prefix_of(this->_app)}
{
    if (this->_app.empty() || this->_app.find_first_of("/\\") != std::string::npos || this->_app.starts_with('.'))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "application name: " + this->_app);
}

std::filesystem::path x::app::Paths::config(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (find_folder is private to this file)
{
    return find_folder(this->_app, this->_prefix, x::app::platform::Folder::Config, "CONFIG", "config");
}

std::filesystem::path x::app::Paths::data(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (find_folder is private to this file)
{
    return find_folder(this->_app, this->_prefix, x::app::platform::Folder::Data, "DATA", "data");
}

std::filesystem::path x::app::Paths::state(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (find_folder is private to this file)
{
    return find_folder(this->_app, this->_prefix, x::app::platform::Folder::State, "STATE", "state");
}

std::filesystem::path x::app::Paths::cache(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (find_folder is private to this file)
{
    return find_folder(this->_app, this->_prefix, x::app::platform::Folder::Cache, "CACHE", "cache");
}

std::filesystem::path x::app::Paths::runtime(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (find_folder is private to this file)
{
    return find_folder(this->_app, this->_prefix, x::app::platform::Folder::Runtime, "RUNTIME", "runtime");
}

std::filesystem::path x::app::home_folder(void) // xstyle: ignore CPP-SINGLE-STATEMENT (platform call of a private header)
{
    return x::app::platform::home();
}

std::filesystem::path x::app::executable_path(void) // xstyle: ignore CPP-SINGLE-STATEMENT (platform call of a private header)
{
    return x::app::platform::executable();
}

std::filesystem::path x::app::expand_home(std::string_view path)
{
    if (path == "~") return x::app::platform::home();
    if (path.starts_with("~/") || path.starts_with("~\\")) return x::app::platform::home() / path.substr(2);
    return std::filesystem::path(path);
}
