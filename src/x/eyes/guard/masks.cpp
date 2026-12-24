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
##  @file masks.cpp

File Description:
##  What of the screen and of the sites is private
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>

#include "x/eyes/guard/masks.hpp"
#include "x/eyes/guard/host.hpp"
#include "x/app/text.hpp"

std::string x::eyes::url_host(std::string_view url)
{
    const std::size_t scheme = url.find("://");

    if (scheme == std::string_view::npos) return {};

    std::string_view rest = url.substr(scheme + 3);

    rest = rest.substr(0, rest.find_first_of("/?#\\"));
    if (const std::size_t at = rest.rfind('@'); at != std::string_view::npos) rest.remove_prefix(at + 1);
    if (rest.starts_with('[')) rest = rest.substr(0, rest.find(']') + 1); // IPv6
    else rest = rest.substr(0, rest.find(':'));
    while (rest.ends_with('.')) rest.remove_suffix(1);
    return x::app::lower(rest);
}

bool x::eyes::wildcard_match(std::string_view pattern, std::string_view text)
{
    const std::string wanted = x::app::lower(pattern);
    const std::string given = x::app::lower(text);
    std::size_t p = 0;
    std::size_t t = 0;
    std::size_t star = std::string::npos;
    std::size_t resume = 0;

    while (t < given.size()) {
        if (p < wanted.size() && wanted[p] == '*') {
            star = p++;
            resume = t;
        } else if (p < wanted.size() && (wanted[p] == '?' || wanted[p] == given[t])) {
            p++;
            t++;
        } else if (star != std::string::npos) {
            p = star + 1;
            t = ++resume;
        } else {
            return false;
        }
    }
    while (p < wanted.size() && wanted[p] == '*') p++;
    return p == wanted.size();
}

bool x::eyes::host_within(std::string_view host, std::string_view domain)
{
    if (host.empty() || domain.empty()) return false;
    return x::eyes::wildcard_match(domain, host) || x::eyes::wildcard_match("*." + std::string{domain}, host);
}

std::vector<x::desktop::Rect> x::eyes::private_areas(const std::vector<x::desktop::WindowInfo>& windows,
    const std::vector<x::eyes::PrivateRule>& rules)
{
    std::vector<x::desktop::Rect> areas;

    for (const x::desktop::WindowInfo& window: windows) {
        if (window.frame.width <= 0 || window.frame.height <= 0) continue;
        for (const x::eyes::PrivateRule& rule: rules) {
            // A site is not known from a window: see private_site()
            if (!rule.site.empty() || (rule.app.empty() && rule.title.empty())) continue;
            if (!rule.app.empty() && !x::eyes::wildcard_match(rule.app, window.app)) continue;
            if (!rule.title.empty() && !x::eyes::wildcard_match(rule.title, window.title)) continue;
            areas.push_back(window.frame);
            break;
        }
    }
    return areas;
}

bool x::eyes::private_site(std::string_view url, const std::vector<x::eyes::PrivateRule>& rules)
{
    const std::string host = x::eyes::url_host(url);

    for (const x::eyes::PrivateRule& rule: rules) {
        if (x::eyes::host_within(host, rule.site)) return true;
    }
    return false;
}
