/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author Tsukini

File Name:
##  @file ntdll.hpp

File Description:
##  Functions of ntdll that have no import library
\**************************************************************/

#ifndef X_APP_PLATFORM_WINDOWS_NTDLL_H
    #define X_APP_PLATFORM_WINDOWS_NTDLL_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Exception
    #define _Encapsulation
    #include <utils/utils.hpp> // utils::encapsulation::SharedObject, utils::exception::IException
    #include <string>          // std::string

namespace x::app::platform { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// nullptr when the system doesn't have it
template<typename Function>
Function ntdll(const std::string& name)
{
    try {
        static utils::encapsulation::SharedObject library("ntdll.dll");
        return library.loadFunction<Function>(name);
    } catch (const utils::exception::IException&) {
        return nullptr;
    }
}

} // namespace end

#endif /* X_APP_PLATFORM_WINDOWS_NTDLL_H */
