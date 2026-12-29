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
##  @file TextField.hpp

File Description:
##  One line text field
\**************************************************************/

#ifndef X_TERM_TEXTFIELD_H
    #define X_TERM_TEXTFIELD_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../../text/unicode.hpp"   // x::term::from_utf32
    #include "../../grid/Grid.hpp"      // x::term::Grid, Rect, Point
    #include "../theme/Theme.hpp"       // x::term::Theme
    #include "../input/Key.hpp"         // x::term::Event
    #include <string_view>              // std::string_view
    #include <cstddef>                  // std::size_t
    #include <string>                   // std::string

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * One line of typed text: characters and paste, backspace, delete, arrows, home, end, ctrl+a / e / u / k / w.
 * A masked one shows bullets and is wiped when dropped.
 * What does not fit is not dropped unseen: cut() and a ! at the end of the field, until the text is erased or set
*/
class TextField {
    private:
        std::u32string _text;
        std::size_t _cursor = 0;
        std::size_t _first = 0; // first character shown
        bool _masked = false;
        bool _cut = false;    // characters were dropped since the last edit

        static constexpr std::size_t LIMIT = 4096; // characters at most

        // ---------- Pre-Function -------- //
        void insert_(const char32_t ch);
        void erase_(const std::size_t from, const std::size_t to);

    public:
        // ---------- Pre-Function -------- //
        void set(std::string_view text); // cursor at the end
        bool handle(const x::term::Event& event); // false: not for the field (enter, escape, tab...)
        x::term::Point draw(x::term::Grid& grid, const x::term::Rect& area, const x::term::Theme& theme); // returns the cursor

        // ------------ Function ---------- //
        _nodiscard std::string text(void) const {return x::term::to_utf8(this->_text);};
        _nodiscard bool cut(void) const         {return this->_cut;};

        // ------------ Operator ---------- //
        TextField& operator=(const TextField& other) = default;
        TextField& operator=(TextField&& other) noexcept = default;

        // ---------- Constructor --------- //
        explicit TextField(std::string_view initial = {}, const bool masked = false);
        TextField(const TextField& other) = default;
        TextField(TextField&& other) noexcept = default;

        // ----------- Destructor --------- //
        ~TextField();
};

} // namespace end

#endif /* X_TERM_TEXTFIELD_H */
