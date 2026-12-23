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
##  @file replay.cpp

File Description:
##  Screen written again for a client that joins
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/grid/render.hpp"
#include "x/term/vt/Vt.hpp"
#include <utility>
#include <array>

std::string x::term::Vt::replay(void) const
{
    const x::term::Size size = this->_screen.size();
    std::string out = this->_modes.alternate ? "\x1b[?1049h" : "\x1b[?1049l";

    // Rows drawn where they are, no wrap of the last column
    out += "\x1b[?7l\x1b[r\x1b[0m\x1b[H\x1b[2J";
    for (int y = 0; y < size.rows; ++y) {
        out += "\x1b[" + std::to_string(y + 1) + ";1H";
        x::term::append_row(this->_screen, y, x::term::Depth::TrueColor, true, out);
    }
    if (this->_top != 0 || this->_bottom != size.rows - 1)
        out += "\x1b[" + std::to_string(this->_top + 1) + ";" + std::to_string(this->_bottom + 1) + "r";

    // <mode, set>
    const std::array<std::pair<const char*, bool>, 8> modes = {{
        {"7", this->_modes.autowrap},
        {"1", this->_modes.application_cursor},
        {"1000", this->_modes.mouse_click},
        {"1002", this->_modes.mouse_drag},
        {"1003", this->_modes.mouse_motion},
        {"1006", this->_modes.mouse_sgr},
        {"1004", this->_modes.focus_events},
        {"2004", this->_modes.bracketed_paste},
    }};
    for (const auto &[mode, set]: modes)
        out += std::string("\x1b[?") + mode + (set ? 'h' : 'l');

    if (!this->_title.empty()) out += "\x1b]2;" + this->_title + "\x07";
    out += x::term::sgr(this->_pen, x::term::Depth::TrueColor);
    out += "\x1b[" + std::to_string(this->_cursor.at.y + 1) + ";" + std::to_string(this->_cursor.at.x + 1) + "H";
    out += "\x1b[" + std::to_string(this->_cursor.shape) + " q";
    out += this->_cursor.visible ? "\x1b[?25h" : "\x1b[?25l";

    // A sequence cut in the middle: its end comes with the next output
    out += this->_sequence + this->_partial;
    return out;
}
