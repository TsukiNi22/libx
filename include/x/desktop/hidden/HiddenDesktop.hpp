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
##  @file HiddenDesktop.hpp

File Description:
##  A desktop nobody sees, for a program driven by another
\**************************************************************/

#ifndef X_DESKTOP_HIDDENDESKTOP_H
    #define X_DESKTOP_HIDDENDESKTOP_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>            // _nodiscard
    #include "../input/IInjector.hpp"     // x::desktop::IInjector
    #include "../window/IWindows.hpp"     // x::desktop::IWindows
    #include "../screen/IScreen.hpp"      // x::desktop::IScreen
    #include "../session.hpp"             // x::desktop::Session
    #include <functional>                 // std::function
    #include <cstddef>                    // std::size_t
    #include <memory>                     // std::unique_ptr
    #include <string>                     // std::string
    #include <vector>                     // std::vector
    #include <map>                        // std::map

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct HiddenOptions {
    x::desktop::Size size{1280, 800};
    std::string compositor; // Linux: program to use, "": the first found of cage, sway, labwc (never installed)
    std::function<std::vector<x::desktop::Rect>(void)> masks; // of the pictures of screen(), see ScreenOptions::masks
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * Linux: a headless Wayland compositor. Windows: a desktop of its own (CreateDesktop). Ends with its owner,
 * the programs started in it too
*/
class HiddenDesktop {
    // xstyle: ignore-next 1 CPP-ACCESS-ORDER (the source builds Impl, declared public)
    public:
        struct Impl;

        // ---------- Pre-Function -------- //
        _nodiscard static std::unique_ptr<x::desktop::HiddenDesktop> create(const x::desktop::HiddenOptions& options, std::string& error);
        _nodiscard x::desktop::Session session(void) const;
        // Variables a program needs to open in it (x::app::CommandOptions::environment); Windows: "X_DESKTOP" = its name
        _nodiscard std::map<std::string, std::string> environment(void) const;
        // Starts it in the desktop, false: not started
        _nodiscard bool start(const std::string& program, const std::vector<std::string>& args, std::string& error);
        _nodiscard std::unique_ptr<x::desktop::IScreen> screen(void);
        _nodiscard std::unique_ptr<x::desktop::IInjector> injector(void);
        _nodiscard std::unique_ptr<x::desktop::IWindows> windows(void);
        _nodiscard std::size_t memory(void) const; // bytes of RAM it uses now

        // ---------- Constructor --------- //
        explicit HiddenDesktop(std::unique_ptr<Impl> impl);

        // ----------- Destructor --------- //
        ~HiddenDesktop();

    private:
        std::unique_ptr<Impl> _impl;
};

} // namespace end

#endif /* X_DESKTOP_HIDDENDESKTOP_H */
