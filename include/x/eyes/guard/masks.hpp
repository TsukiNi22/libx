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
##  @file masks.hpp

File Description:
##  What a picture must not show: windows and sites of the private rules
\**************************************************************/

#ifndef X_EYES_MASKS_H
    #define X_EYES_MASKS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                  // _nodiscard
    #include <x/desktop/window/IWindows.hpp>    // x::desktop::WindowInfo
    #include <x/desktop/geometry.hpp>           // x::desktop::Rect
    #include <string_view>                      // std::string_view
    #include <string>                           // std::string
    #include <vector>                           // std::vector

namespace x::eyes { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
// '*' and '?' wildcards, whatever the case; an empty field matches anything, a rule with every field empty nothing
struct PrivateRule {
    std::string app;
    std::string title;
    std::string site; // host of an url, a subdomain matches
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// The frames to paint over (x::desktop::masked, ScreenOptions::masks), rules with a site apart
_nodiscard std::vector<x::desktop::Rect> private_areas(const std::vector<x::desktop::WindowInfo>& windows, const std::vector<x::eyes::PrivateRule>& rules);
_nodiscard bool private_site(std::string_view url, const std::vector<x::eyes::PrivateRule>& rules);

} // namespace end

#endif /* X_EYES_MASKS_H */
