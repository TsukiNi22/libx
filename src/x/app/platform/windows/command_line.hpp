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
##  @file command_line.hpp

File Description:
##  Command line of Windows
\**************************************************************/

#ifndef X_APP_PLATFORM_COMMANDLINE_H
    #define X_APP_PLATFORM_COMMANDLINE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string>           // std::string, std::wstring
    #include <vector>           // std::vector

namespace x::app::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::wstring command_line(const std::vector<std::string>& words); // UTF-8 words, CommandLineToArgvW quoting

} // namespace end

#endif /* X_APP_PLATFORM_COMMANDLINE_H */
