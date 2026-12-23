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
##  @file Renderer.cpp

File Description:
##  Screen sent to the terminal, changes only
\**************************************************************/

// xstyle: ignore-file LU-ANSI (terminal sequences are what is written here)

#define _Attribute
#include <utils/utils.hpp>
#include "x/term/tui/Renderer.hpp"

static std::string move_to_(const int x, const int y)
{
    return "\x1b[" + std::to_string(y + 1) + ";" + std::to_string(x + 1) + "H";
}

void x::term::Renderer::present(const x::term::Grid& frame, const std::optional<x::term::Point> cursor)
{
    const x::term::Size size = frame.size();
    const bool whole = this->_shown.empty() || !(size == this->_size);
    bool changed = whole || cursor != this->_cursor;
    std::string out = "\x1b[?2026h\x1b[?25l"; // one synchronized update

    if (whole) {
        out += "\x1b[0m\x1b[2J";
        this->_shown.assign(static_cast<std::size_t>(size.rows), std::string{});
        this->_size = size;
    }
    for (int y = 0; y < size.rows; ++y) {
        std::string row = x::term::render_row(frame, y, this->_capabilities.depth, this->_capabilities.unicode);
        std::string& shown = this->_shown[static_cast<std::size_t>(y)];

        if (row == shown) continue;
        out += move_to_(0, y) + row;
        shown = std::move(row);
        changed = true;
    }
    if (!changed) return;
    this->_cursor = cursor;
    if (cursor) out += move_to_(cursor->x, cursor->y) + "\x1b[?25h";
    out += "\x1b[?2026l";
    this->_terminal.write(out);
}
