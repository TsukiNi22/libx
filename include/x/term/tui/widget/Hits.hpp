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
##  @file Hits.hpp

File Description:
##  Clickable areas of a frame
\**************************************************************/

#ifndef X_TERM_HITS_H
    #define X_TERM_HITS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../../grid/Cell.hpp"      // x::term::Rect
    #include "../input/Key.hpp"         // x::term::Event
    #include <functional>               // std::function
    #include <utility>                  // std::pair
    #include <vector>                   // std::vector

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// The clickable areas of a frame: filled while drawing it, cleared before the next one
class Hits {
    private:
        std::vector<std::pair<x::term::Rect, std::function<void(void)>>> _areas; // <area, action of a left click>

    public:
        // ---------- Pre-Function -------- //
        _nodiscard bool handle(const x::term::Event& event) const; // a left press on an area: its action, the last added first

        // ------------ Function ---------- //
        inline void add(const x::term::Rect& area, std::function<void(void)> action) {this->_areas.emplace_back(area, std::move(action));};
        inline void clear(void)                                                      {this->_areas.clear();};
};

} // namespace end

#endif /* X_TERM_HITS_H */
