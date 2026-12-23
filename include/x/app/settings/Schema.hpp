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
##  @file Schema.hpp

File Description:
##  Typed and checked keys of a settings structure
\**************************************************************/

#ifndef X_APP_SCHEMA_H
    #define X_APP_SCHEMA_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include "access.hpp"       // x::app::Value, find_key, make_key, convert
    #include <type_traits>      // std::type_identity_t
    #include <functional>       // std::function
    #include <algorithm>        // std::clamp, std::ranges::find
    #include <string>           // std::string
    #include <vector>           // std::vector

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */

// Called on a value just read: `previous` is the one before (the default)
template<typename M>
using Check = std::function<void(M& value, const M& previous)>;

//----------------------------------------------------------------//
/* CLASS */

/*
 * Fields of a settings struct and their keys:
 *   schema.field("port", &Settings::port, x::app::clamp<std::uint16_t>(1024, 65535))
 *         .field("links", &Settings::links, x::app::one_of<std::string>({"ask", "open", "never"}));
*/
template<typename T>
class Schema {
    private:
        struct Field {
            std::function<void(const x::app::Value&, T&)> read;
            std::function<void(const T&, x::app::Value&)> write;
        };

        std::vector<Field> _fields;

    public:
        // ------------ Function ---------- //
        template<typename M>
        x::app::Schema<T>& field(const std::string& key, M T::* member, std::type_identity_t<x::app::Check<M>> check = {})
        {
            this->_fields.push_back({
                [key, member, check](const x::app::Value& from, T& into) {
                    const x::app::Value* value = x::app::find_key(from, key);
                    M read = into.*member;

                    if (value == nullptr || !x::app::convert(*value, read)) return;
                    if (check) check(read, into.*member);
                    into.*member = read;
                },
                [key, member](const T& from, x::app::Value& into) {x::app::make_key(into, key) = from.*member;},
            });
            return *this;
        }

        // A missing or mistyped key keeps the value of `into`
        void read(const x::app::Value& from, T& into) const
        {
            for (const Field& f: this->_fields)
                f.read(from, into);
        }

        // The other keys of `into` are kept
        void write(const T& from, x::app::Value& into) const
        {
            for (const Field& f: this->_fields)
                f.write(from, into);
        }
};

//----------------------------------------------------------------//
/* PROTOTYPE */

template<typename M>
_nodiscard x::app::Check<M> clamp(const M min, const M max)
{
    return [min, max](M& value, const M&) {value = std::clamp(value, min, max);};
}

// Another value: the previous one is kept
template<typename M>
_nodiscard x::app::Check<M> one_of(std::vector<M> choices)
{
    return [choices](M& value, const M& previous) {
        if (std::ranges::find(choices, value) == choices.end()) value = previous;
    };
}

} // namespace end

#endif /* X_APP_SCHEMA_H */
