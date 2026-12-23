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
##  @file backends.hpp

File Description:
##  The input backends of Linux and what they read from the session
\**************************************************************/

#ifndef X_DESKTOP_INPUT_BACKENDS_H
    #define X_DESKTOP_INPUT_BACKENDS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>               // _cold, _nodiscard
    #include "x/desktop/input/IInjector.hpp" // x::desktop::IInjector, x::desktop::InjectorOptions, x::desktop::LockKeys
    #include "x/desktop/input/Layout.hpp"    // x::desktop::Layout
    #include <memory>                        // std::unique_ptr
    #include <string>                        // std::string

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */

/* backends: nullptr and its reason when it cannot start */
_cold _nodiscard std::unique_ptr<x::desktop::IInjector> create_uinput_injector(const x::desktop::InjectorOptions& options, std::string& error);
_cold _nodiscard std::unique_ptr<x::desktop::IInjector> create_xtest_injector(const x::desktop::InjectorOptions& options, std::string& error);

/* session */
_cold _nodiscard x::desktop::Layout load_session_layout(const x::desktop::Session& session); // not loaded without libxkbcommon
_cold _nodiscard x::desktop::LockKeys read_lock_keys(void); // from the keyboard LEDs

} // namespace end

#endif /* X_DESKTOP_INPUT_BACKENDS_H */
