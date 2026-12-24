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
##  @file unsupported.cpp

File Description:
##  User services of the systems without systemd: none
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/service/Service.hpp"
#include "x/app/platform/system.hpp"
#include <string>

//----------------------------------------------------------------//
/* FUNCTION */

_cold static utils::exception::ErrorException unsupported(void)
{
    return utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, std::string(x::app::platform::service_absent()));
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

bool x::app::Service::installed(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    return false;
}

void x::app::Service::install(const x::app::Unit&) const // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    throw unsupported();
}

void x::app::Service::remove(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    throw unsupported();
}

bool x::app::Service::control(std::string_view) const // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    throw unsupported();
}

bool x::app::Service::active(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    throw unsupported();
}

bool x::app::Service::failed(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (one definition per platform)
{
    throw unsupported();
}

std::filesystem::path x::app::Service::timerFile(void) const
{
    return {};
}

bool x::app::Service::timerInstalled(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (no systemd here)
{
    return false;
}

bool x::app::Service::installTimer(const x::app::Timer&) const // xstyle: ignore CPP-SINGLE-STATEMENT (no systemd here)
{
    throw unsupported();
}

void x::app::Service::removeTimer(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (no systemd here)
{
    throw unsupported();
}
