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
##  @file plan.hpp

File Description:
##  Text turned into key taps of a layout, for a backend that only knows physical keys
\**************************************************************/

#ifndef X_DESKTOP_PLAN_H
    #define X_DESKTOP_PLAN_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _hot, _nodiscard
    #include "Layout.hpp"       // x::desktop::Layout
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <vector>           // std::vector

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct KeyStep {
    int evdev = 0;
    bool down = false;

    bool operator==(const x::desktop::KeyStep&) const = default;
};

//----------------------------------------------------------------//
/* TYPEDEF */
using KeyTap = std::vector<x::desktop::KeyStep>; // one character: a few balanced events

//----------------------------------------------------------------//
/* PROTOTYPE */

// Layout loaded: its keys, its dead keys, ctrl + shift + u for the rest. Else ASCII through the US layout
// `dropped`: the characters with no way to be typed, none of them in the result
_hot _nodiscard std::vector<x::desktop::KeyTap> plan_text(const x::desktop::Layout& layout, std::string_view text, std::size_t* dropped = nullptr);

} // namespace end

#endif /* X_DESKTOP_PLAN_H */
