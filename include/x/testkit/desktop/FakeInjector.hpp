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
##  @file FakeInjector.hpp

File Description:
##  Injector writing what it is asked in a journal, in place of the mouse and the keyboard
\**************************************************************/

#ifndef X_TESTKIT_FAKEINJECTOR_H
    #define X_TESTKIT_FAKEINJECTOR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>               // _nodiscard
    #include "x/desktop/input/IInjector.hpp" // x::desktop::IInjector, MouseButton
    #include <string_view>                   // std::string_view
    #include <string>                        // std::string
    #include <vector>                        // std::vector
    #include <format>                        // std::format
    #include <set>                           // std::set

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * Journal lines: "move <x> <y>", "button <value> down|up", "wheel <dx> <dy>", "key <code> down|up", "text <text>"
 * releaseAll() writes the "up" of what is still held
 * Frozen: what is held is released, then nothing is written until lifted
*/
class FakeInjector final: public x::desktop::IInjector {
    private:
        std::vector<std::string> _journal;
        std::set<std::string> _keys; // down
        std::set<x::desktop::MouseButton> _buttons; // down
        bool _frozen = false;

    public:
        // ---------- Pre-Function -------- //
        void mouseButton(const x::desktop::MouseButton button, const bool down) override;
        void key(std::string_view code, const bool down) override;
        void releaseAll(void) override;
        bool freeze(const bool frozen) override;

        // ------------ Function ---------- //
        /* getter */
        _nodiscard std::string name(void) const override                      {return "fake";};
        _nodiscard std::string error(void) const override                     {return "";};
        _nodiscard inline bool frozen(void) const                             {return this->_frozen;};
        _nodiscard inline const std::vector<std::string>& journal(void) const {return this->_journal;};
        _nodiscard inline bool idle(void) const                               {return this->_keys.empty() && this->_buttons.empty();}; // nothing held
        void mouseMove(const int x, const int y) override                     {if (!this->_frozen) this->_journal.push_back(std::format("move {} {}", x, y));};
        void mouseWheel(const int dx, const int dy) override                  {if (!this->_frozen) this->_journal.push_back(std::format("wheel {} {}", dx, dy));};
        void text(std::string_view text) override                             {if (!this->_frozen) this->_journal.push_back(std::format("text {}", text));};
};

} // namespace end

#endif /* X_TESTKIT_FAKEINJECTOR_H */
