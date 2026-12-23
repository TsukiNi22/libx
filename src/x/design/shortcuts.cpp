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
##  @file shortcuts.cpp

File Description:
##  Lookup of the common keyboard shortcuts
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/design/shortcuts.hpp"
#include <algorithm>

const x::design::Shortcut* x::design::find_shortcut(std::string_view id)
{
    const auto it = std::ranges::find(x::design::shortcuts, id, &x::design::Shortcut::id);

    return it == x::design::shortcuts.end() ? nullptr : &*it;
}

std::vector<std::string_view> x::design::split_keys(std::string_view keys)
{
    std::vector<std::string_view> found;

    while (!keys.empty()) {
        const std::size_t end = keys.find("; ");
        const std::string_view key = keys.substr(0, end);

        if (!key.empty()) found.push_back(key);
        if (end == std::string_view::npos) break;
        keys.remove_prefix(end + 2);
    }
    return found;
}
