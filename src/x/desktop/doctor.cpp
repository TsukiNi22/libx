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
##  @file doctor.cpp

File Description:
##  Probes of the desktop backends for the --doctor report
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/clipboard/IClipboard.hpp"
#include "x/desktop/doctor.hpp"
#include <memory>
#include <string>

//----------------------------------------------------------------//
/* TOOLS */

// Missing backend: a warning, the application works without it
template<typename T>
_cold static x::app::CheckResult result_of(const std::unique_ptr<T>& backend, const std::string& error)
{
    if (backend) return {x::app::Health::Ok, backend->name(), ""};
    return {x::app::Health::Warning, error, ""};
}

//----------------------------------------------------------------//
/* FUNCTION */

void x::desktop::add_checks(x::app::Doctor& doctor, const x::desktop::WindowsOptions& windows, const x::desktop::InjectorOptions& input)
{
    (void)doctor.add("windows", [windows](void) {
        std::string error;
        const std::unique_ptr<x::desktop::IWindows> backend = x::desktop::create_windows(windows, error);
        return result_of(backend, error);
    });
    (void)doctor.add("input", [input](void) {
        std::string error;
        const std::unique_ptr<x::desktop::IInjector> backend = x::desktop::create_injector(input, error);
        return result_of(backend, error);
    });
    (void)doctor.add("clipboard", [session = input.session](void) {
        std::string error;
        const std::unique_ptr<x::desktop::IClipboard> backend = x::desktop::create_clipboard({.session = session}, error);
        return result_of(backend, error);
    });
}
