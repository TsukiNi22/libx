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
##  Checks of x::security in the --doctor report
\**************************************************************/

#ifndef X_SECURITY_DOCTOR_H
    #define X_SECURITY_DOCTOR_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>          // _cold
    #include <x/app/doctor/Doctor.hpp>  // x::app::Doctor

namespace x::security { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
_cold void add_checks(x::app::Doctor& doctor); // TLS and post-quantum, argon2id, secret storage

} // namespace end

#endif /* X_SECURITY_DOCTOR_H */
