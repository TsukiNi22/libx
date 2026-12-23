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
##  @file Vt.hpp

File Description:
##  Screen model of a terminal
\**************************************************************/

#ifndef X_TERM_VT_H
    #define X_TERM_VT_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard, _hot
    #include "../grid/Grid.hpp"     // x::term::Grid, Cell, Style, Size, Point
    #include <string_view>          // std::string_view
    #include <cstddef>              // std::size_t
    #include <cstdint>              // std::uint64_t
    #include <string>               // std::string
    #include <vector>               // std::vector
    #include <deque>                // std::deque
    #include <span>                 // std::span

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct Cursor {
    x::term::Point at;
    bool visible = true;
    int shape = 0; // DECSCUSR: 0-2 block, 3-4 underline, 5-6 bar

    bool operator==(const Cursor& other) const = default;
};

// What the application of the terminal asked for
struct Modes {
    bool autowrap = true; // ?7
    bool alternate = false; // ?47, ?1047, ?1049: alternate screen
    bool application_cursor = false; // ?1: the arrows send ESC O x
    bool bracketed_paste = false; // ?2004
    bool synchronizing = false; // ?2026: a frame being written
    bool mouse_click = false; // ?1000
    bool mouse_drag = false; // ?1002
    bool mouse_motion = false; // ?1003
    bool mouse_sgr = false; // ?1006
    bool focus_events = false; // ?1004

    _nodiscard inline bool mouse(void) const {return this->mouse_click || this->mouse_drag || this->mouse_motion;};
    bool operator==(const Modes& other) const = default;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Screen of a terminal: the bytes of the application in, a grid of cells out (xterm: cursor, SGR with 256 and 24 bit
 * colors, erase, insert, delete, scroll region, alternate screen, history, title, the usual private modes and reports)
*/
class Vt {
    private:
        x::term::Grid _screen;
        x::term::Grid _primary; // kept while the alternate screen is shown
        std::deque<std::vector<x::term::Cell>> _history; // oldest first
        std::size_t _keep = 0; // rows of history at most
        x::term::Cursor _cursor;
        x::term::Cursor _savedCursor;
        x::term::Style _pen; // of what comes next
        x::term::Style _savedPen;
        x::term::Modes _modes;
        int _top = 0; // scroll region, inclusive
        int _bottom = 0;
        bool _wrapPending = false; // the last column was written: the next character goes to the next line
        std::string _sequence; // escape sequence being read
        std::string _partial; // UTF-8 character being read
        std::string _title;
        std::string _replies;
        char32_t _last = 0; // last character printed, for its repetition
        bool _insert = false; // IRM: characters shift the rest of the row
        std::uint64_t _changes = 0;
        std::vector<std::uint64_t> _rowChanges; // value of _changes at the last change of each row

        // ---------- Pre-Function -------- //
        /* parsing */
        _hot void byte_(const char byte);
        void control_(const char byte); // C0 control character
        void escape_(const char byte); // next byte of an escape sequence
        void single_(const char kind); // ESC x
        void csi_(std::string_view body, const char final);
        void privateModes_(const std::vector<int>& params, const bool enabled);
        void sgr_(std::string_view body);
        void osc_(std::string_view body);

        /* screen */
        void restart_(void); // everything but the history, the title and the pending replies
        _hot void print_(const char32_t ch);
        void lineFeed_(void);
        void reverseFeed_(void);
        void move_(const int x, const int y);
        void scroll_(const int top, const int bottom, const int count);
        void erase_(const int from_x, const int from_y, const int to_x, const int to_y); // inclusive
        void alternate_(const bool enabled);
        void touch_(const int from, const int to); // rows changed

        // ------------ Function ---------- //
        _nodiscard inline x::term::Style blank_(void) const {return {{}, this->_pen.bg, 0};}; // erased cells keep the background

    public:
        // ---------- Pre-Function -------- //
        _hot void feed(std::string_view bytes); // what the application wrote, cut anywhere
        void resize(const x::term::Size size);
        void reset(void); // as new, history dropped
        _nodiscard std::string replay(void) const; // bytes that draw this screen and its modes on an empty terminal
        _nodiscard std::string takeReplies(void); // answers to the reports asked, to write back to the application

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const x::term::Grid& screen(void) const                                  {return this->_screen;};
        _nodiscard inline x::term::Size size(void) const                                           {return this->_screen.size();};
        _nodiscard inline const x::term::Cursor& cursor(void) const                                {return this->_cursor;};
        _nodiscard inline const x::term::Modes& modes(void) const                                  {return this->_modes;};
        _nodiscard inline const std::string& title(void) const                                     {return this->_title;};
        _nodiscard inline std::size_t history(void) const                                          {return this->_history.size();};
        _nodiscard inline std::span<const x::term::Cell> historyRow(const std::size_t index) const {return index < this->_history.size() ? std::span<const x::term::Cell>(this->_history[index]) : std::span<const x::term::Cell>{};}; // 0: oldest, as wide as the screen was then
        _nodiscard inline std::uint64_t changes(void) const                                        {return this->_changes;}; // grows at every change
        _nodiscard inline std::uint64_t rowChanges(const int y) const                              {return y >= 0 && y < static_cast<int>(this->_rowChanges.size()) ? this->_rowChanges[static_cast<std::size_t>(y)] : 0;}; // changes() of the last change of a row
        _nodiscard std::string text(void) const                                                    {return this->_screen.plain();}; // the screen as plain lines

        // ---------- Constructor --------- //
        explicit Vt(const x::term::Size size, const std::size_t history = 0);
};

} // namespace end

#endif /* X_TERM_VT_H */
