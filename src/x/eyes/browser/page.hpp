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
##  @file page.hpp

File Description:
##  The script run in a world apart of each page
\**************************************************************/

#ifndef X_EYES_PAGE_H
    #define X_EYES_PAGE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #include <string_view>  // std::string_view

namespace x::eyes { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * A function of one argument, a JSON text {"op": ..., ...}, answering a JSON text. It runs in an isolated world:
 * the page neither sees nor changes what it keeps. Nothing of the page is ever evaluated, the arguments are data
*/
_nodiscard std::string_view page_script(void);

} // namespace end

#endif /* X_EYES_PAGE_H */
