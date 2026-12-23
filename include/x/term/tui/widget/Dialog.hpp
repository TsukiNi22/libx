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
##  @file Dialog.hpp

File Description:
##  Dialog: text, confirmation or input
\**************************************************************/

#ifndef X_TERM_DIALOG_H
    #define X_TERM_DIALOG_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _nodiscard
    #include "../../grid/Grid.hpp"      // x::term::Grid, Point
    #include "x/design/Texts.hpp"       // x::design::Texts
    #include "../theme/Theme.hpp"       // x::term::Theme
    #include "../input/Key.hpp"         // x::term::Event
    #include "TextField.hpp"            // x::term::TextField
    #include <string_view>              // std::string_view
    #include <optional>                 // std::optional
    #include <cstddef>                  // std::size_t
    #include <string>                   // std::string
    #include <vector>                   // std::vector

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Answer {
    Open, // still shown
    Accepted,
    Cancelled, // escape, or n
};

//----------------------------------------------------------------//
/* CLASS */

// A box over the frame: a text to read, a question (y / n, or a word to type) or a value to type
class Dialog {
    private:
        enum class Kind {Text, Confirm, Input};

        Kind _kind = Kind::Text;
        std::string _title;
        std::vector<std::string> _lines;
        std::string _word; // Confirm: to type, empty: y / n
        x::term::TextField _field;
        std::size_t _scroll = 0;

        // ---------- Constructor --------- //
        Dialog(const Kind kind, std::string title, std::vector<std::string> lines);

    public:
        // ---------- Pre-Function -------- //
        _nodiscard static Dialog confirm(std::string title, std::vector<std::string> lines = {}, std::string word = {});
        _nodiscard static Dialog input(std::string title, std::string_view initial = {}, const bool masked = false);
        _nodiscard x::term::Answer handle(const x::term::Event& event);
        std::optional<x::term::Point> draw(x::term::Grid& grid, const x::term::Theme& theme, const x::design::Texts& texts = {}); // centered; returns the cursor of the field

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline std::string value(void) const                                  {return this->_field.text();}; // typed
        _nodiscard static Dialog text(std::string title, std::vector<std::string> lines) {return Dialog(Kind::Text, std::move(title), std::move(lines));}; // enter or escape closes
};

} // namespace end

#endif /* X_TERM_DIALOG_H */
