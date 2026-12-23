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
##  Dependencies of the suite section, for --doctor
\**************************************************************/

#ifndef X_SUITE_DOCTOR_H
    #define X_SUITE_DOCTOR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>         // _cold
    #include "x/app/doctor/Doctor.hpp" // x::app::Doctor
    #include <string>                  // std::string

namespace x::suite { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold void add_checks(x::app::Doctor& doctor, const std::string& curl = "curl"); // "update": the download program

} // namespace end

#endif /* X_SUITE_DOCTOR_H */
