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
##  @file environment.cpp

File Description:
##  What the environment says of the session
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/app/environment.hpp"

//----------------------------------------------------------------//
/* FUNCTION */
bool x::app::has_display(const x::app::Environment& environment)
{
    #ifdef _WIN32
        (void)environment; // there is always a desktop to show a window on
        return true;
    #else
        return environment("WAYLAND_DISPLAY").has_value() || environment("DISPLAY").has_value();
    #endif
}

bool x::app::has_display(void) // xstyle: ignore CPP-SINGLE-STATEMENT (#ifdef of the system kept out of the header)
{
    return x::app::has_display(x::app::process_environment());
}
