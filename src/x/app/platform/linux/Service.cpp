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
##  @file Service.cpp

File Description:
##  User service of systemd
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/app/service/Service.hpp"
#include "x/app/process/Command.hpp"
#include "x/app/paths/files.hpp"
#include <system_error>

// Run a program of the PATH, its output dropped. -1: not started
static int run(const std::string& program, const std::vector<std::string>& arguments)
{
    const x::app::CommandOptions options = {.timeout = std::chrono::minutes(2), .errors = x::app::ErrorOutput::Dropped, .capture = false};

    return x::app::run_command(program, arguments, options).code;
}

x::app::Service::Service(std::string name, std::string systemctl)
: _name{std::move(name)}, _systemctl{std::move(systemctl)}
{
    x::app::check_name(this->_name);
}

std::filesystem::path x::app::Service::file(void) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return x::app::platform::system_folder(x::app::platform::Folder::Config, "systemd") / "user" / (this->_name + ".service");
}

bool x::app::Service::installed(void) const
{
    std::error_code error;

    return std::filesystem::exists(this->file(), error);
}

void x::app::Service::install(const x::app::Unit& unit) const
{
    x::app::write_file(this->file(), x::app::unit_text(unit), x::app::Access::Shared);
    (void)run(this->_systemctl, {"--user", "daemon-reload"});
}

void x::app::Service::remove(void) const
{
    std::error_code error;

    if (!this->installed()) return;
    (void)run(this->_systemctl, {"--user", "disable", "--now", this->_name + ".service"});
    if (!std::filesystem::remove(this->file(), error) || error)
        throw utils::exception::ErrorException(utils::exception::InternalCode::Write, this->file().string() + ": " + error.message());
    (void)run(this->_systemctl, {"--user", "daemon-reload"});
}

bool x::app::Service::control(std::string_view verb) const
{
    if (verb != "start" && verb != "stop" && verb != "restart" && verb != "enable" && verb != "disable")
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "service verb: " + std::string(verb));
    return run(this->_systemctl, {"--user", std::string(verb), this->_name + ".service"}) == 0;
}

bool x::app::Service::active(void) const
{
    return run(this->_systemctl, {"--user", "is-active", "--quiet", this->_name + ".service"}) == 0;
}
