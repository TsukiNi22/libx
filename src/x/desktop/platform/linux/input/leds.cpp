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
##  @file leds.cpp

File Description:
##  Lock keys of the keyboards, from their LEDs
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/input/backends.hpp"
#include <system_error>
#include <filesystem>
#include <fstream>

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::LockKeys x::desktop::read_lock_keys(void)
{
    x::desktop::LockKeys keys;
    bool numLed = false;
    bool num = false;
    std::error_code failed;

    for (const std::filesystem::directory_entry& led: std::filesystem::directory_iterator("/sys/class/leds", failed)) {
        const std::string name = led.path().filename().string();
        const bool isCaps = name.ends_with("::capslock");
        const bool isNum = name.ends_with("::numlock");
        if (!isCaps && !isNum) continue;

        std::ifstream brightness(led.path() / "brightness");
        int value = 0;
        if (!(brightness >> value)) continue;
        if (isCaps) keys.caps = keys.caps || value > 0;
        if (isNum) {
            numLed = true;
            num = num || value > 0;
        }
    }
    // No LED (laptop): the digits of a numpad are the common state
    keys.num = numLed ? num : true;
    return keys;
}
