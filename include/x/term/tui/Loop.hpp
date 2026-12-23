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
##  @file Loop.hpp

File Description:
##  Event loop of a terminal interface
\**************************************************************/

#ifndef X_TERM_LOOP_H
    #define X_TERM_LOOP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "input/KeyParser.hpp"          // x::term::KeyParser, Event
    #include "Renderer.hpp"                 // x::term::Renderer, ITerminal, Capabilities, Grid
    #include <functional>                   // std::function
    #include <optional>                     // std::optional
    #include <chrono>                       // std::chrono::milliseconds, steady_clock
    #include <atomic>                       // std::atomic

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * The loop of a terminal interface: reads the input, gives the events (a size change included), draws a frame after
 * each of them, a tick or a redraw(). run() enters the terminal and always leaves it. SIGINT, SIGTERM and SIGHUP
 * leave it too, then are raised again (run() returns if the program survives them), unless keepSignals()
*/
class Loop {
    public: // xstyle: ignore CPP-ACCESS-ORDER (public types the private members name)
        using Draw = std::function<std::optional<x::term::Point>(x::term::Grid&)>; // the frame is blank; returns the cursor
        using Handle = std::function<void(const x::term::Event&)>;

    private:
        x::term::ITerminal& _terminal;
        x::term::Renderer _renderer;
        x::term::KeyParser _parser;
        x::term::Grid _frame;
        std::function<void(void)> _tick;
        std::chrono::milliseconds _period{0}; // 0: no tick
        std::chrono::steady_clock::time_point _nextTick;
        std::chrono::steady_clock::time_point _lastInput; // a lone ESC is given once nothing followed it
        std::atomic<bool> _running = false;
        std::atomic<bool> _dirty = true;
        bool _signals = true; // the terminal is given back before a signal ends the program

        // ---------- Pre-Function -------- //
        void draw_(const Draw& draw);
        bool step_(const Handle& handle); // false: the input is closed

    public:
        static constexpr std::chrono::milliseconds POLL{50}; // longest wait for input, also the delay of a lone ESC

        // ---------- Pre-Function -------- //
        void run(const Handle& handle, const Draw& draw, const x::term::TerminalModes& modes = {}); // until quit() or the input closes
        void every(const std::chrono::milliseconds period, std::function<void(void)> tick); // called by the loop, then a redraw

        // ------------ Function ---------- //
        inline void quit(void)        {this->_running = false;}; // any thread
        inline void redraw(void)      {this->_dirty = true;}; // any thread
        inline void keepSignals(void) {this->_signals = false;}; // the program handles the signals itself, before run()

        // ---------- Constructor --------- //
        Loop(x::term::ITerminal& terminal, const x::term::Capabilities& capabilities): _terminal{terminal}, _renderer{terminal, capabilities} { /* Nothing */ };
};

} // namespace end

#endif /* X_TERM_LOOP_H */
