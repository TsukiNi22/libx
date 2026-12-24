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
// Same rules, only the words that need it quoted: cmd.exe and others read their switches bare
_nodiscard std::wstring plain_line(const std::vector<std::string>& words);
/*
 * Line of "cmd.exe" running a .bat or .cmd script: the arguments reach it as text, never as commands.
 * Throws InvalidArgument on what cannot be passed: a control character (line break), a line over 8191
*/
_nodiscard std::wstring script_line(const std::wstring& script, const std::vector<std::string>& args);

} // namespace end

#endif /* X_APP_PLATFORM_COMMANDLINE_H */
