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
##  @file KeyParser.hpp

File Description:
##  Events read from the input of a terminal
\**************************************************************/

#ifndef X_TERM_KEYPARSER_H
    #define X_TERM_KEYPARSER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard, _hot
    #include "Key.hpp"          // x::term::Event
    #include <string_view>      // std::string_view
    #include <cstddef>          // std::size_t
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::term { // namespace start

//----------------------------------------------------------------//
/* CLASS */

/*
 * Bytes of a terminal in, events out: characters, Ctrl and Alt keys, arrows and function keys, SGR mouse, bracketed
 * paste. A lone ESC waits (it may start a sequence) until flush(): called when no byte came for a short while.
 * The answers of a terminal (OSC, DCS, APC, cursor position) are not keys: they give nothing
 * The bytes kept are wiped after use: a typed secret passes here
*/
class KeyParser {
    private:
        static constexpr std::size_t SEQUENCE_LIMIT = 64; // a longer unfinished sequence is dropped
        static constexpr std::size_t PASTE_LIMIT = 4 * 1024 * 1024; // the rest of a longer paste is dropped, Paste::cut tells it
        static constexpr std::size_t REPLY_LIMIT = 4096; // of an answer kept while its end is waited
        static constexpr std::size_t TYPED_LIMIT = 32; // an unfinished answer not longer than this was typed

        std::string _pending; // start of an unfinished key
        std::string _paste;
        bool _pasting = false;
        bool _cut = false; // of the paste under way
        std::size_t _positions = 0; // cursor positions asked, not answered

        // ---------- Pre-Function -------- //
        _hot _nodiscard std::size_t key_(std::string_view bytes, std::vector<x::term::Event>& events, const bool alt); // bytes used, 0: more needed
        std::size_t paste_(std::string_view bytes, std::vector<x::term::Event>& events); // bytes used

    public:
        // ---------- Pre-Function -------- //
        _hot _nodiscard std::vector<x::term::Event> feed(std::string_view bytes);
        _nodiscard std::vector<x::term::Event> flush(void); // the waiting ESC is the Escape key

        // ------------ Function ---------- //
        /* setter */
        // "CSI 6 n" was written: the next "CSI row ; column R" is its answer, even when it reads like F3 with a modifier
        inline void expectPosition(void) {++this->_positions;};

        /* getter */
        _nodiscard inline bool pending(void) const {return !this->_pending.empty();};

        // ------------ Operator ---------- //
        KeyParser& operator=(const KeyParser& other) = delete;
        KeyParser& operator=(KeyParser&& other) = delete;

        // ---------- Constructor --------- //
        KeyParser() = default;
        KeyParser(const KeyParser& other) = delete;
        KeyParser(KeyParser&& other) = delete;

        // ----------- Destructor --------- //
        ~KeyParser();
};

} // namespace end

#endif /* X_TERM_KEYPARSER_H */
