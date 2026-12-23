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
##  @file open.cpp

File Description:
##  A web page opened in the browser of the user
\**************************************************************/

#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "x/app/platform/system.hpp"
#include "x/app/open.hpp"
#include <functional>
#include <algorithm>

//----------------------------------------------------------------//
/* FUNCTION */

bool x::app::open_url(const std::string& url)
{
    const std::function<bool(const char)> refused = [](const char c) {return (c >= 0 && c <= ' ') || c == 127;};

    if ((!url.starts_with("http://") && !url.starts_with("https://")) || std::ranges::any_of(url, refused))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "Not a web address: " + url);
    return x::app::platform::open_with_desktop(url);
}
