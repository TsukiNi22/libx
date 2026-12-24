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
##  @file camera.hpp

File Description:
##  What a screen backend does, and what is common to all of them
\**************************************************************/

#ifndef X_DESKTOP_CAMERA_H
    #define X_DESKTOP_CAMERA_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>               // _nodiscard
    #include "x/desktop/window/IWindows.hpp" // x::desktop::IWindows, x::desktop::WindowsOptions
    #include "x/desktop/screen/IScreen.hpp"  // x::desktop::IScreen, x::desktop::Monitor, x::desktop::Image
    #include <string_view>                   // std::string_view
    #include <functional>                    // std::function
    #include <optional>                      // std::optional
    #include <memory>                        // std::unique_ptr, std::shared_ptr
    #include <string>                        // std::string
    #include <vector>                        // std::vector

namespace x::desktop { // namespace start

//----------------------------------------------------------------//
/* CLASS */

// What a system gives: the pictures before the masks. Only reached through create_masked_screen
class ICamera {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard virtual std::vector<x::desktop::Monitor> monitors(void) = 0;
        // area: never empty. The picture has the size of the area, black where no monitor is
        _nodiscard virtual std::optional<x::desktop::Image> capture(const x::desktop::Rect& area, std::string& error) = 0;
        _nodiscard virtual std::optional<x::desktop::Rect> frameOf(const std::uint64_t id, std::string& error) = 0;
        _nodiscard virtual std::string name(void) const = 0;

        // ------------ Function ---------- //
        _nodiscard virtual std::shared_ptr<void> scope(void) {return {};}; // held while the desktop pixels are read

        // ----------- Destructor --------- //
        virtual ~ICamera() = default;
};

// The window list of a session, opened at the first use
class WindowFrames {
    private:
        x::desktop::WindowsOptions _options;
        std::unique_ptr<x::desktop::IWindows> _windows;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::optional<x::desktop::Rect> of(const std::uint64_t id, std::string& error);

        // ---------- Constructor --------- //
        explicit WindowFrames(const x::desktop::WindowsOptions& options): _options{options} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* PROTOTYPE */
/* screen */
_nodiscard std::unique_ptr<x::desktop::IScreen> create_masked_screen(std::unique_ptr<x::desktop::ICamera> camera,
    std::function<std::vector<x::desktop::Rect>(void)> masks);

/* areas */
_nodiscard x::desktop::Rect intersection(const x::desktop::Rect& first, const x::desktop::Rect& second); // empty: {}
_nodiscard x::desktop::Rect bounds(const std::vector<x::desktop::Monitor>& monitors); // what holds every monitor

/* pictures */
_nodiscard x::desktop::Image black_image(const int width, const int height);
_hot _nodiscard x::desktop::Image resized(const x::desktop::Image& image, const int width, const int height);
_hot void paste_image(x::desktop::Image& canvas, const x::desktop::Image& part, const x::desktop::Rect& where); // part resized to where
_nodiscard std::optional<x::desktop::Image> read_ppm(std::string_view bytes); // binary PPM (P6), what grim gives

} // namespace end

#endif /* X_DESKTOP_CAMERA_H */
