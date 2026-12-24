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
##  @file system.hpp

File Description:
##  What the system tells about the machine and the process
\**************************************************************/

#ifndef X_APP_SYSTEM_H
    #define X_APP_SYSTEM_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <optional>         // std::optional
    #include <string>           // std::string
    #include <ctime>            // std::tm, std::time_t

namespace x::app { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard long long process_id(void);
_nodiscard std::string host_name(void);
_nodiscard std::tm local_time(const std::time_t time); // thread safe
_nodiscard std::tm utc_time(const std::time_t time); // thread safe
// Windows: the console reads and writes UTF-8, for a command line program (restored at its end). Linux: nothing
void utf8_console(void);
// Windows: the console made for this program alone is closed, before a window is shown. Linux: nothing
void release_console(void);
void set_environment(const std::string& name, const std::optional<std::string>& value); // of the process, nullopt: removed

} // namespace end

#endif /* X_APP_SYSTEM_H */
