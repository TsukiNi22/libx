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
##  @file console.hpp

File Description:
##  The terminal this program runs in, taken as it is: raw bytes and secrets
\**************************************************************/

#ifndef X_TERM_CONSOLE_H
    #define X_TERM_CONSOLE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _cold, _hot, _nodiscard
    #include "grid/Cell.hpp"    // x::term::Size
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <chrono>           // std::chrono::milliseconds
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// Raw mode while it lives, the former one put back after: a pass-through to another terminal (ITerminal draws one)
class RawConsole {
    private:
        struct State;
        std::unique_ptr<State> _state;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard x::term::Size size(void) const; // 80 x 24 when unknown
        _hot _nodiscard bool read(std::string& out, const std::chrono::milliseconds timeout); // appends what was typed, false: the input ended
        _hot void write(std::string_view bytes); // stops at an output which is gone

        // ------------ Operator ---------- //
        x::term::RawConsole& operator=(const x::term::RawConsole& other) = delete;

        // ---------- Constructor --------- //
        RawConsole(); // throws CliTTY without a terminal
        RawConsole(const x::term::RawConsole& other) = delete;

        // ----------- Destructor --------- //
        ~RawConsole();
};

//----------------------------------------------------------------//
/* PROTOTYPE */

/*
 * One line typed without echo, the prompt written on the error output; read from the input as it is when it is no
 * terminal (then no prompt). Nothing after the line is consumed. nullopt: nothing to read, or interrupted
*/
_cold _nodiscard std::optional<std::string> read_secret(std::string_view prompt);

/*
 * One "y / N" question, written with its answer on the error output: y or yes is true, anything else false (Enter
 * included). What was typed before the question is dropped. nullopt: no terminal, not answered before `limit`,
 * asked to stop (x::app::wait_stop), or Ctrl+D; Ctrl+C gives the terminal back then interrupts (x::app::interrupt).
 * Not while a RawConsole lives
*/
_cold _nodiscard std::optional<bool> ask_yes(std::string_view question, const std::chrono::milliseconds limit);

} // namespace end

#endif /* X_TERM_CONSOLE_H */
