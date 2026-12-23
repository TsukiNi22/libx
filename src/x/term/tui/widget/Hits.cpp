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
##  @file Hits.cpp

File Description:
##  Areas of the screen the mouse can reach
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/tui/widget/Hits.hpp"

bool x::term::Hits::handle(const x::term::Event& event) const
{
    const x::term::Mouse* mouse = std::get_if<x::term::Mouse>(&event);

    if (mouse == nullptr || mouse->button != x::term::MouseButton::Left || mouse->action != x::term::MouseAction::Press) return false;
    for (auto it = this->_areas.rbegin(); it != this->_areas.rend(); ++it) {
        if (!it->first.contains(mouse->at) || !it->second) continue;

        // A copy: the action may clear the areas
        const std::function<void(void)> action = it->second;
        action();
        return true;
    }
    return false;
}
