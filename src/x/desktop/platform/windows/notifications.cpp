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
##  @file notifications.cpp

File Description:
##  Notifications of Windows, only given to a packaged application
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/notifications/Notifications.hpp"

//----------------------------------------------------------------//
/* DEFINE */

#define UNAVAILABLE "Windows gives its notifications (UserNotificationListener) to packaged applications only"

//----------------------------------------------------------------//
/* STRUCT */

struct x::desktop::Notifications::Impl {
};

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::Notifications::Notifications(std::function<void(const x::desktop::Notice&)> listener, const std::size_t kept)
{
    (void)listener;
    (void)kept;
}

x::desktop::Notifications::~Notifications() = default;

std::vector<x::desktop::Notice> x::desktop::Notifications::recent(void) const
{
    return {};
}

std::string x::desktop::Notifications::error(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (never inline, one per system)
{
    return UNAVAILABLE;
}
