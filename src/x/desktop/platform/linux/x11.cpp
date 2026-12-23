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
##  @file x11.cpp

File Description:
##  Definition of the X11Display's methods
\**************************************************************/

#define _Attribute
#define _Exception
#define _Encapsulation
#include <utils/utils.hpp>
#include "x/desktop/platform/linux/x11.hpp"
#include <algorithm>
#include <memory>
#include <vector>
#include <mutex>

//----------------------------------------------------------------//
/* STRUCT */

// The displays of the backends, whose errors are not the ones of the application
struct Displays {
    std::mutex lock;
    std::vector<Display*> open;
    XErrorHandler previous = nullptr;
};

//----------------------------------------------------------------//
/* TOOLS */

_cold static Displays& displays(void)
{
    static Displays all;

    return all;
}

_cold static int ignore_own_errors(Display* display, XErrorEvent* event)
{
    XErrorHandler previous = nullptr;
    {
        std::lock_guard<std::mutex> lock(displays().lock);
        if (std::find(displays().open.begin(), displays().open.end(), display) != displays().open.end()) return 0;
        previous = displays().previous;
    }
    return previous != nullptr ? previous(display, event) : 0;
}

// Xlib ends the process when the server dies, unless told otherwise
_cold static void keep_running(Display* display, void* broken)
{
    (void)display;
    *static_cast<bool*>(broken) = true;
}

// Loaded once, nullptr when the library is not installed
_cold static const x::desktop::X11Library* library(void)
{
    static const std::unique_ptr<x::desktop::X11Library> loaded = [](void) -> std::unique_ptr<x::desktop::X11Library> {
        try {
            return std::make_unique<x::desktop::X11Library>();
        } catch (const utils::exception::IException& e) {
            return nullptr;
        }
    }();

    return loaded.get();
}

//----------------------------------------------------------------//
/* FUNCTION */

x::desktop::X11Display::X11Display(std::string& error): _x{library()}
{
    if (this->_x == nullptr) {
        error = "libX11 is not installed";
        return;
    }
    this->_display = this->_x->openDisplay(nullptr);
    if (this->_display == nullptr) {
        error = "cannot open the X display";
        return;
    }

    this->_x->setIOErrorExitHandler(this->_display, &keep_running, &this->_broken);

    std::lock_guard<std::mutex> lock(displays().lock);
    // Installed again each time: a toolkit may have replaced it since
    const XErrorHandler replaced = this->_x->setErrorHandler(&ignore_own_errors);
    if (replaced != &ignore_own_errors) displays().previous = replaced;
    displays().open.push_back(this->_display);
}

x::desktop::X11Display::~X11Display() noexcept
{
    if (this->_display == nullptr) return;
    (void)this->_x->closeDisplay(this->_display);

    std::lock_guard<std::mutex> lock(displays().lock);
    (void)std::erase(displays().open, this->_display);
}
