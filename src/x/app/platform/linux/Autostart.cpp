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
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/service/Autostart.hpp"
#include "x/app/platform/system.hpp"
#include "x/app/service/Service.hpp"
#include "x/app/paths/files.hpp"
#include <system_error>

static std::filesystem::path entry_file(const std::string& name)
{
    return x::app::platform::system_folder(x::app::platform::Folder::Config, "autostart") / (name + ".desktop");
}

x::app::Autostart::Autostart(std::string name)
: _name{std::move(name)}
{
    x::app::check_name(this->_name);
}

bool x::app::Autostart::enabled(void) const
{
    std::error_code error;

    return std::filesystem::exists(entry_file(this->_name), error);
}

void x::app::Autostart::enable(const std::vector<std::string>& command, const std::string& description) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    x::app::write_file(entry_file(this->_name), x::app::desktop_entry(this->_name, command, description), x::app::Access::Shared);
}

void x::app::Autostart::disable(void) const
{
    std::error_code error;

    (void)std::filesystem::remove(entry_file(this->_name), error);
    if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Write, this->_name + ": " + error.message());
}
