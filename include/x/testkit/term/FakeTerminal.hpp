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
##  @file FakeTerminal.hpp

File Description:
##  Scripted terminal of a test
\**************************************************************/

#ifndef X_TESTKIT_FAKETERMINAL_H
    #define X_TESTKIT_FAKETERMINAL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                      // _nodiscard
    #include <x/term/tui/terminal/ITerminal.hpp>    // x::term::ITerminal, TerminalModes, Size
    #include <x/term/vt/Vt.hpp>                     // x::term::Vt
    #include <string_view>                          // std::string_view
    #include <string>                               // std::string
    #include <deque>                                // std::deque

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// The terminal of a test: scripted input, what is written drawn on a screen. Input used up: closed
class FakeTerminal final: public x::term::ITerminal {
    private:
        std::deque<std::string> _input; // one chunk per read, empty: a timeout
        std::string _output;
        x::term::Vt _screen;
        x::term::TerminalModes _modes;
        int _entered = 0;
        int _left = 0;

    public:
        // ---------- Pre-Function -------- //
        void enter(const x::term::TerminalModes& modes = {}) override;
        _nodiscard std::size_t read(std::span<char> out, const std::chrono::milliseconds timeout) override; // never waits
        void write(std::string_view bytes) override;

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline const std::string& output(void) const           {return this->_output;};
        _nodiscard inline const x::term::Vt& screen(void) const           {return this->_screen;};
        _nodiscard inline const x::term::TerminalModes& modes(void) const {return this->_modes;};
        _nodiscard inline int entered(void) const                         {return this->_entered;};
        _nodiscard inline int left(void) const                            {return this->_left;};
        void leave(void) noexcept override                                {if (this->_left < this->_entered) ++this->_left;};
        _nodiscard x::term::Size size(void) const override                {return this->_screen.size();};
        void type(std::string_view bytes)                                 {if (!bytes.empty()) this->_input.emplace_back(bytes);}; // one read of the input
        void idle(void)                                                   {this->_input.emplace_back();}; // one read that times out
        void resize(const x::term::Size size)                             {this->_screen.resize(size);};

        // ---------- Constructor --------- //
        explicit FakeTerminal(const x::term::Size size = {}): _screen{size} { /* Nothing */ };
};

} // namespace end

#endif /* X_TESTKIT_FAKETERMINAL_H */
