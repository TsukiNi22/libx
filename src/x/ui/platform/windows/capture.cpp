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
##  @file capture.cpp

File Description:
##  A window kept out of the screen pictures: Windows
\**************************************************************/

#include <windows.h> // xstyle: ignore CPP-INCLUDE-ORDER (windows.h first)
#define _Attribute
#include <utils/utils.hpp>
#include "x/ui/overlay/Overlay.hpp"

#ifndef WDA_EXCLUDEFROMCAPTURE
    #define WDA_EXCLUDEFROMCAPTURE 0x00000011 // Windows 10 2004, older: the window is black in the pictures
#endif

_nodiscard bool x::ui::hide_from_capture(QWidget* widget)
{
    if (widget == nullptr) return false;
    return SetWindowDisplayAffinity(reinterpret_cast<HWND>(widget->window()->winId()), WDA_EXCLUDEFROMCAPTURE) != FALSE;
}
