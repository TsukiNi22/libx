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
##  @file geometry.hpp

File Description:
##  Sizes and rectangles of the desktop, in pixels
\**************************************************************/

#ifndef X_DESKTOP_GEOMETRY_H
    #define X_DESKTOP_GEOMETRY_H

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Size {
    int width = 0;
    int height = 0;

    bool operator==(const x::desktop::Size&) const = default;
};

struct Rect {
    int x = 0; // left of the desktop, negative on a monitor left of the primary one
    int y = 0;
    int width = 0;
    int height = 0;

    bool operator==(const x::desktop::Rect&) const = default;
};

} // namespace end

#endif /* X_DESKTOP_GEOMETRY_H */
