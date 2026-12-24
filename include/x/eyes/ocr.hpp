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
##  @file ocr.hpp

File Description:
##  Text read from a picture by tesseract
\**************************************************************/

#ifndef X_EYES_OCR_H
    #define X_EYES_OCR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include <x/desktop/screen/Image.hpp>   // x::desktop::Image
    #include <x/desktop/geometry.hpp>       // x::desktop::Rect
    #include <string_view>                  // std::string_view
    #include <optional>                     // std::optional
    #include <string>                       // std::string

namespace x::eyes { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// nullopt: no reader on this computer (tesseract, found at run time) or it failed
_nodiscard std::optional<std::string> read_area(const x::desktop::Image& image);
_nodiscard std::optional<x::desktop::Rect> find_text(const x::desktop::Image& image, std::string_view words); // nullopt: not found, or no reader

} // namespace end

#endif /* X_EYES_OCR_H */
