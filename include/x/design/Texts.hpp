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
##  @file Texts.hpp

File Description:
##  Texts in English and French: the common ones (design/texts/) and the ones of the application
\**************************************************************/

#ifndef X_DESIGN_TEXTS_H
    #define X_DESIGN_TEXTS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "x/app/settings/access.hpp"    // x::app::Value
    #include <initializer_list>             // std::initializer_list
    #include <string_view>                  // std::string_view
    #include <cstddef>                      // std::size_t
    #include <utility>                      // std::pair
    #include <string>                       // std::string
    #include <map>                          // std::map

namespace x::design { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */

// Values of the "{name}" places of a text: {{"name", "phone"}, {"n", "3"}}
using Values = std::initializer_list<std::pair<std::string_view, std::string_view>>;

//----------------------------------------------------------------//
/* ENUM */
enum class Language {
    En,
    Fr,
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * The texts of one language. A key of the application wins over the common one of the same name.
 * A missing key is shown as ⟦key⟧: visible on purpose
*/
class Texts {
    private:
        struct Entry {
            std::string en;
            std::string fr;
        };

        std::map<std::string, Entry, std::less<>> _added; // by the application
        x::design::Language _language = x::design::Language::En;

        // ---------- Pre-Function -------- //
        _nodiscard std::string_view find_(std::string_view key) const; // empty: unknown

    public:
        // ---------- Pre-Function -------- //
        /* setup */
        void add(std::string key, std::string en, std::string fr);
        void load(const x::app::Value& texts); // {"key": {"en": "...", "fr": "..."}}, throws InvalidArgument

        /* text */
        _nodiscard std::string get(std::string_view key) const;
        _nodiscard std::string get(std::string_view key, const x::design::Values values) const;
        _nodiscard std::string plural(std::string_view key, const std::size_t n) const; // "<key>.one" / "<key>.other", {n}

        // ------------ Function ---------- //
        /* getter */
        _nodiscard inline bool has(std::string_view key) const     {return !this->find_(key).empty();};
        _nodiscard inline x::design::Language language(void) const {return this->_language;};
        /* setter */
        inline void setLanguage(const x::design::Language language) {this->_language = language;};

        // ---------- Constructor --------- //
        Texts() = default;
        explicit Texts(const x::design::Language language): _language{language} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* language */
_nodiscard x::design::Language parse_language(std::string_view name, const x::design::Language fallback = x::design::Language::En); // "fr", "fr_FR.UTF-8" -> Fr
_nodiscard x::design::Language system_language(void); // LC_ALL, LC_MESSAGES, LANG
_nodiscard x::design::Language resolve_language(std::string_view setting); // "auto" or empty: the one of the system
_nodiscard inline std::string_view language_code(const x::design::Language language) {return language == x::design::Language::Fr ? "fr" : "en";};

/* text */
_nodiscard std::string fill(std::string_view text, const x::design::Values values); // unknown places are kept

//----------------------------------------------------------------//
/* FUNCTION */
inline std::string x::design::Texts::get(std::string_view key, const x::design::Values values) const {return x::design::fill(this->get(key), values);};

} // namespace end

#endif /* X_DESIGN_TEXTS_H */
