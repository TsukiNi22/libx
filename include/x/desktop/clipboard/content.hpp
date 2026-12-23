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
##  @file content.hpp

File Description:
##  What a paste gives: the files copied, else a picture, else a text
\**************************************************************/

#ifndef X_DESKTOP_CONTENT_H
    #define X_DESKTOP_CONTENT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _nodiscard
    #include "IClipboard.hpp"   // x::desktop::IClipboard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <cstddef>          // std::size_t
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct ContentLimits {
    std::size_t text = 1024 * 1024;
    std::size_t picture = 16 * 1024 * 1024;
};

struct ClipContent {
    std::vector<std::filesystem::path> files; // regular files of this computer copied
    std::string picture; // bytes of a picture
    std::string pictureType = ""; // its MIME type
    std::string text;
    std::string why; // nothing (or not everything) to paste: why, one short line
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold _nodiscard x::desktop::ClipContent read_content(x::desktop::IClipboard& clipboard, const x::desktop::ContentLimits& limits = {});
_cold _nodiscard std::vector<std::filesystem::path> parse_uri_list(std::string_view list); // local "file:" URIs, decoded

} // namespace end

#endif /* X_DESKTOP_CONTENT_H */
