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
##  @file toml.hpp

File Description:
##  TOML text: parse, write and edit in place
\**************************************************************/

#ifndef X_APP_SETTINGS_TOML_H
    #define X_APP_SETTINGS_TOML_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "x/app/settings/access.hpp"    // x::app::Value
    #include <string_view>                  // std::string_view
    #include <optional>                     // std::optional
    #include <string>                       // std::string

// Internal: TOML text <-> Value
namespace x::app::toml_text { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard x::app::Value parse(std::string_view text, const std::string& name); // throws Parser; dates become strings
_nodiscard std::string key(std::string_view name); // quoted when needed
_nodiscard std::string inline_value(const x::app::Value& value); // of one "key = value" line
_nodiscard std::string table(const x::app::Value& values, const std::string& path); // the keys of a table and its sections
_nodiscard x::app::Value without_nulls(x::app::Value values); // TOML has no null

// The text with the changes of `before` -> `after` applied in place, comments kept.
// nullopt: a change this can't do, the caller writes the whole document
_nodiscard std::optional<std::string> edit(const std::string& text, const x::app::Value& before, const x::app::Value& after);

} // namespace end

#endif /* X_APP_SETTINGS_TOML_H */
