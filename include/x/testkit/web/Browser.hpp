/*******************************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file Browser.hpp

File Description:
##  Drives a web application in a headless Firefox, as a user
\*******************************************************************************/

#ifndef X_TESTKIT_BROWSER_H
    #define X_TESTKIT_BROWSER_H

    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "Marionette.hpp"            // x::testkit::Marionette, IChannel
    #include <x/app/settings/access.hpp> // x::app::Value
    #include <x/app/doctor/Doctor.hpp>   // x::app::find_program
    #include <string_view>               // std::string_view
    #include <filesystem>                // std::filesystem::path
    #include <chrono>                    // std::chrono::milliseconds
    #include <memory>                    // std::unique_ptr
    #include <string>                    // std::string
    #include <vector>                    // std::vector

namespace x::testkit { // namespace start

//----------------------------------------------------------------//
/* STRUCT */
struct BrowserOptions {
    std::filesystem::path program; // empty: the Firefox of the PATH
    bool headless = true;
    bool dark = false; // the theme of the system, as the pages see it
    int width = 1280;
    int height = 800;
    std::chrono::milliseconds timeout{30000}; // of the start and of each command
};

//----------------------------------------------------------------//
/* STRUCT */
struct BrowserProcess; // the browser and its profile, both removed with it (platform/<os>/)

//----------------------------------------------------------------//
/* CLASS */

// Elements are named by a CSS selector (the first match). Every command waits for its answer
class Browser {
    private:
        std::unique_ptr<x::testkit::BrowserProcess> _process; // nullptr: a channel was given
        std::unique_ptr<x::testkit::Marionette> _marionette;

        // ---------- Pre-Function -------- //
        _nodiscard std::string element_(std::string_view selector); // its id, throws UnknownKey

    public:
        static constexpr std::chrono::milliseconds TIMEOUT{5000}; // of a wait, by default

        // ---------- Pre-Function -------- //
        /* page */
        void open(std::string_view url);
        _nodiscard x::app::Value execute(std::string_view script, const x::app::Value& arguments = x::app::Value::array()); // body of a function, its return
        void screenshot(const std::filesystem::path& file); // PNG of the whole page, throws Write

        /* actions */
        void click(std::string_view selector);
        void type(std::string_view selector, std::string_view text);
        void press(std::string_view keys); // "Ctrl+K", "Tab", "Escape": to the element with the focus

        /* reading */
        _nodiscard bool exists(std::string_view selector);
        _nodiscard std::string text(std::string_view selector); // shown
        _nodiscard bool waitFor(std::string_view selector, const std::chrono::milliseconds timeout = TIMEOUT); // present and visible
        _nodiscard bool waitText(std::string_view text, const std::chrono::milliseconds timeout = TIMEOUT);
        _nodiscard std::vector<std::string> errors(void); // uncaught errors of the page since open()

        /* accessibility */
        _nodiscard std::vector<std::string> unnamed(void); // focusable elements without a name, as HTML
        _nodiscard std::vector<std::string> tabOrder(const std::size_t steps); // id or text of what Tab goes through

        // ------------ Function ---------- //
        _nodiscard static bool available(void) {return x::app::find_program("firefox").has_value();}; // a Firefox is there: else the test is skipped

        // ---------- Constructor --------- //
        explicit Browser(const x::testkit::BrowserOptions& options = {}); // starts Firefox, throws Process
        explicit Browser(std::unique_ptr<x::testkit::IChannel> channel); // a browser already there (or a fake)

        // ----------- Destructor --------- //
        ~Browser();
};

} // namespace end

#endif /* X_TESTKIT_BROWSER_H */
