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
##  @file access.hpp

File Description:
##  Values of the settings by dotted keys
\**************************************************************/

#ifndef X_APP_ACCESS_H
    #define X_APP_ACCESS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>      // _nodiscard
    #include <nlohmann/json.hpp>    // nlohmann::json
    #include <string_view>          // std::string_view
    #include <type_traits>          // std::is_integral_v, std::is_same_v
    #include <utility>              // std::in_range
    #include <string>               // std::string

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* TYPEDEF */
using Value = nlohmann::json;

//----------------------------------------------------------------//
/* PROTOTYPE */
/* keys: "a.b.c" goes through the objects */
_nodiscard const x::app::Value* find_key(const x::app::Value& root, std::string_view key);
_nodiscard x::app::Value& make_key(x::app::Value& root, std::string_view key); // objects created on the way
bool erase_key(x::app::Value& root, std::string_view key);
// member of an object: "" when absent, not a text, or `object` not an object
_nodiscard std::string string_member(const x::app::Value& object, const char* key);

// false (value unchanged): another type, or a number out of the range of T
template<typename T>
_nodiscard bool convert(const x::app::Value& from, T& into)
{
    if constexpr (std::is_same_v<T, bool>) {
        if (!from.is_boolean()) return false;
    } else if constexpr (std::is_integral_v<T>) {
        if (from.is_number_unsigned()) {
            if (!std::in_range<T>(from.get<std::uint64_t>())) return false;
        } else if (!from.is_number_integer() || !std::in_range<T>(from.get<std::int64_t>()))
            return false;
    } else if constexpr (std::is_floating_point_v<T>) {
        if (!from.is_number()) return false;
    }

    try {
        into = from.get<T>();
    } catch (const nlohmann::json::exception&) {
        return false;
    }
    return true;
}

} // namespace end

#endif /* X_APP_ACCESS_H */
