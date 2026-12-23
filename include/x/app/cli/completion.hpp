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
##  @file completion.hpp

File Description:
##  Completion scripts of bash, zsh and fish
\**************************************************************/

#ifndef X_APP_COMPLETION_H
    #define X_APP_COMPLETION_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #define _Arguments
    #include <utils/utils.hpp>  // _nodiscard, utils::arguments::ArgParser
    #include <string_view>      // std::string_view
    #include <optional>         // std::optional
    #include <string>           // std::string
    #include <vector>           // std::vector
    #include <map>              // std::map

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class Shell {
    Bash,
    Zsh,
    Fish,
};

//----------------------------------------------------------------//
/* STRUCT */
struct Completion {
    std::string program; // name typed
    std::vector<std::string> commands; // words accepted as first argument
    std::map<std::string, std::vector<std::string>> values; // long flag name -> its choices
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::optional<x::app::Shell> shell_named(std::string_view name);

// Script of a shell, built from the flags of the parser
_nodiscard std::string completion_script(const x::app::Shell shell, const utils::arguments::ArgParser& parser, const x::app::Completion& completion);

} // namespace end

#endif /* X_APP_COMPLETION_H */
