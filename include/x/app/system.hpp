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
void set_environment(const std::string& name, const std::optional<std::string>& value); // of the process, nullopt: removed

} // namespace end

#endif /* X_APP_SYSTEM_H */
