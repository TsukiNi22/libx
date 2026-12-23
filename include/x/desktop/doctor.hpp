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
##  @file doctor.hpp

File Description:
##  Desktop backends in the --doctor report of an application
\**************************************************************/

#ifndef X_DESKTOP_DOCTOR_H
    #define X_DESKTOP_DOCTOR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _cold
    #include "x/app/doctor/Doctor.hpp"   // x::app::Doctor
    #include "window/IWindows.hpp"       // x::desktop::WindowsOptions
    #include "input/IInjector.hpp"       // x::desktop::InjectorOptions

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

// Probes "windows", "input" and "clipboard": a missing backend is a warning, the application works without it
_cold void add_checks(x::app::Doctor& doctor, const x::desktop::WindowsOptions& windows, const x::desktop::InjectorOptions& input);

} // namespace end

#endif /* X_DESKTOP_DOCTOR_H */
