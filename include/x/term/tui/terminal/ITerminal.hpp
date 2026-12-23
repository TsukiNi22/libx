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
##  @file ITerminal.hpp

File Description:
##  Terminal of a terminal interface
\**************************************************************/

#ifndef X_TERM_ITERMINAL_H
    #define X_TERM_ITERMINAL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../../grid/Cell.hpp"      // x::term::Size
    #include <string_view>              // std::string_view
    #include <cstddef>                  // std::size_t
    #include <chrono>                   // std::chrono::milliseconds
    #include <memory>                   // std::unique_ptr
    #include <span>                     // std::span

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* STRUCT */

// What enter() turns on, beside the raw mode and UTF-8
struct TerminalModes {
    bool alternate = true; // alternate screen: nothing stays in the scrollback
    bool mouse = true; // SGR mouse reports: clicks and wheel
    bool motion = false; // every mouse move too
    bool paste = true; // bracketed paste
};

//----------------------------------------------------------------//
/* CLASS */

// The terminal of this process
class ITerminal {
    public:
        static constexpr std::size_t CLOSED = static_cast<std::size_t>(-1); // read: the input is closed

        // ---------- Pre-Function -------- //
        virtual void enter(const x::term::TerminalModes& modes = {}) = 0; // raw (no echo, no signal keys), cursor hidden; throws CliTTY
        virtual void leave(void) noexcept = 0; // everything enter() changed, back; twice is once
        _nodiscard virtual x::term::Size size(void) const = 0; // read at each call: a resize is seen by the loop
        _nodiscard virtual std::size_t read(std::span<char> out, const std::chrono::milliseconds timeout) = 0; // bytes, 0: timeout, CLOSED
        virtual void write(std::string_view bytes) = 0;

        // ------------ Operator ---------- //
        ITerminal& operator=(const ITerminal& other) = delete;
        ITerminal& operator=(ITerminal&& other) = delete;

        // ---------- Constructor --------- //
        ITerminal() = default;
        ITerminal(const ITerminal& other) = delete;
        ITerminal(ITerminal&& other) = delete;

        // ----------- Destructor --------- //
        virtual ~ITerminal() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard bool is_terminal(void); // standard input and output are a terminal
_nodiscard std::unique_ptr<x::term::ITerminal> make_terminal(void); // of this process; throws CliTTY when there is none

} // namespace end

#endif /* X_TERM_ITERMINAL_H */
