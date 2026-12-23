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
##  You know, I don t think there are good or bad descriptions,
##  for me, life is all about functions...
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/service/Service.hpp"

// No user service on Windows: the applications use x::app::Autostart

_cold static utils::exception::ErrorException unsupported(void)
{
    return utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, "no user service on Windows");
}

x::app::Service::Service(std::string name, std::string systemctl)
: _name{std::move(name)}, _systemctl{std::move(systemctl)}
{
    x::app::check_name(this->_name);
}

std::filesystem::path x::app::Service::file(void) const
{
    return {};
}

bool x::app::Service::installed(void) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    return false;
}

void x::app::Service::install(const x::app::Unit&) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    throw unsupported();
}

void x::app::Service::remove(void) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    throw unsupported();
}

bool x::app::Service::control(std::string_view) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    throw unsupported();
}

bool x::app::Service::active(void) const // xstyle: ignore CPP-SINGLE-STATEMENT
{
    throw unsupported();
}
