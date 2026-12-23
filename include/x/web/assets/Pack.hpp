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
##  @file Pack.hpp

File Description:
##  Files embedded in a binary by web/pack/embed.py (CMake: x_web_pack)
\**************************************************************/

#ifndef X_WEB_PACK_H
    #define X_WEB_PACK_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include <string_view>  // std::string_view
    #include <cstddef>      // std::size_t
    #include <span>         // std::span

namespace x::web { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct PackEntry {
    std::string_view path; // "/js/app.js"
    std::string_view mime; // Content-Type
    std::string_view etag; // SHA-256 (hex) of the file before gzip
    const unsigned char* data = nullptr; // gzip
    std::size_t size = 0;
};

struct Pack {
    std::span<const x::web::PackEntry> entries; // sorted by path (bytes order)
};

//----------------------------------------------------------------//
/* PROTOTYPE */
// Theme and components of libx: x/x.css, x/x.js (served under "/x/", see Assets::addLibrary)
x::web::Pack library_pack(void);

} // namespace end

#endif /* X_WEB_PACK_H */
