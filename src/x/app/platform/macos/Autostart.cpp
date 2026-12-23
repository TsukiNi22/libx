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
##  @file Autostart.cpp

File Description:
##  Start with the session on macOS (LaunchAgents)
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/service/Autostart.hpp"
#include "x/app/platform/system.hpp"
#include "x/app/service/Service.hpp"
#include "x/app/paths/files.hpp"
#include <system_error>

//----------------------------------------------------------------//
/* FUNCTION */

static std::filesystem::path agent_file(const std::string& name)
{
    return x::app::platform::home() / "Library" / "LaunchAgents" / (name + ".plist");
}

x::app::Autostart::Autostart(std::string name)
: _name{std::move(name)}
{
    x::app::check_name(this->_name);
}

bool x::app::Autostart::enabled(void) const
{
    std::error_code error;

    return std::filesystem::exists(agent_file(this->_name), error);
}

void x::app::Autostart::enable(const std::vector<std::string>& command, const std::string&) const // xstyle: ignore CPP-SINGLE-STATEMENT (agent_file is private to this file)
{
    x::app::write_file(agent_file(this->_name), x::app::launch_agent(this->_name, command), x::app::Access::Shared);
}

void x::app::Autostart::disable(void) const
{
    std::error_code error;

    (void)std::filesystem::remove(agent_file(this->_name), error);
    if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, this->_name + ": " + error.message());
}
