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
##  @file Image.hpp

File Description:
##  A picture in memory: PNG, JPEG, crop, masks, difference
\**************************************************************/

#ifndef X_DESKTOP_IMAGE_H
    #define X_DESKTOP_IMAGE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard, _hot
    #include "../geometry.hpp"  // x::desktop::Rect
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <cstdint>          // std::uint8_t
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Image {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> rgba; // width * height * 4, lines from the top

    _nodiscard bool empty(void) const {return this->width <= 0 || this->height <= 0;};
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* files */
_nodiscard std::string png(const x::desktop::Image& image, const int maxSide = 0); // maxSide: scaled down to it, 0: as is. "": empty image
_nodiscard std::string jpeg(const x::desktop::Image& image, const int quality = 80, const int maxSide = 0); // quality 1 to 100
_nodiscard std::optional<x::desktop::Image> read_png(std::string_view bytes); // nullopt: not a PNG, or over 100 million pixels

/* work */
_nodiscard x::desktop::Image crop(const x::desktop::Image& image, const x::desktop::Rect& area); // the part inside the image
_nodiscard x::desktop::Image scaled(const x::desktop::Image& image, const int maxSide); // never enlarged
_nodiscard x::desktop::Image masked(x::desktop::Image image, const std::vector<x::desktop::Rect>& areas); // painted over, black
// 0 (same) to 1, sizes that differ: 1. `where`: what holds every pixel that changed
_hot _nodiscard double difference(const x::desktop::Image& before, const x::desktop::Image& after, x::desktop::Rect* where = nullptr);

} // namespace end

#endif /* X_DESKTOP_IMAGE_H */
