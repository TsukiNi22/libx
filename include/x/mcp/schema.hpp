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
##  @file schema.hpp

File Description:
##  JSON schema of the arguments of a tool and their check
\**************************************************************/

#ifndef X_MCP_SCHEMA_H
    #define X_MCP_SCHEMA_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include <x/app/settings/access.hpp>    // x::app::Value
    #include <string_view>                  // std::string_view
    #include <optional>                     // std::optional
    #include <string>                       // std::string
    #include <vector>                       // std::vector

namespace x::mcp { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
/* properties */
_nodiscard x::app::Value string_property(std::string_view description);
_nodiscard x::app::Value integer_property(std::string_view description);
_nodiscard x::app::Value number_property(std::string_view description);
_nodiscard x::app::Value boolean_property(std::string_view description);
_nodiscard x::app::Value object_property(std::string_view description);
_nodiscard x::app::Value array_property(x::app::Value items, std::string_view description);

/* schema of the arguments */
_nodiscard x::app::Value object_schema(x::app::Value properties = x::app::Value::object(), const std::vector<std::string>& required = {});
// nullopt: the arguments match (required keys present, declared keys of their type), else why not
_nodiscard std::optional<std::string> check_arguments(const x::app::Value& schema, const x::app::Value& arguments);

} // namespace end

#endif /* X_MCP_SCHEMA_H */
