/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author TsukiNi

File Name:
##  @file toml_library.hpp

File Description:
##  toml++, without the assumptions a malformed file breaks
\**************************************************************/

#ifndef X_APP_TOML_LIBRARY_H
    #define X_APP_TOML_LIBRARY_H

    //----------------------------------------------------------------//
    /* DEFINE */

    // toml++ 3.4 assumes what it has not checked ("[{" read as a table header): an abort in debug, undefined
    // behavior in release. Without the assumptions its own checks report a parse error
    #define TOML_HEADER_ONLY 1
    #define TOML_ASSERT(expr) static_assert(true)
    #include <toml++/impl/preprocessor.hpp> // TOML_ASSERT_ASSUME, redefined below
    #undef TOML_ASSERT_ASSUME
    #define TOML_ASSERT_ASSUME(expr) static_assert(true)

    //----------------------------------------------------------------//
    /* INCLUDE */

    #include <toml++/toml.hpp> // toml::parse, toml::table, toml::node

#endif /* X_APP_TOML_LIBRARY_H */
