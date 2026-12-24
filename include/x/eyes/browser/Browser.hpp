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
##  @file Browser.hpp

File Description:
##  A browser driven by WebDriver BiDi (Firefox) or CDP (Chromium)
\**************************************************************/

#ifndef X_EYES_BROWSER_H
    #define X_EYES_BROWSER_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                              // _nodiscard
    #include <x/desktop/accessibility/IAccessibility.hpp>   // x::desktop::Element, ReadOptions
    #include <x/desktop/screen/Image.hpp>                   // x::desktop::Image
    #include <x/app/privilege/Secret.hpp>                   // x::app::Secret
    #include <string_view>                                  // std::string_view
    #include <filesystem>                                   // std::filesystem::path
    #include <functional>                                   // std::function
    #include <optional>                                     // std::optional
    #include <chrono>                                       // std::chrono::milliseconds
    #include <memory>                                       // std::unique_ptr
    #include <string>                                       // std::string
    #include <vector>                                       // std::vector

namespace x::eyes { // namespace start

//----------------------------------------------------------------//
/* ENUM */
enum class BrowserKind {
    Firefox,
    Chromium,
};

enum class BrowserEventKind {
    TabOpened,
    TabClosed,
    Navigated, // detail: the url
    Download, // detail: the file
    Dialog, // detail: its text
    Stopped, // the browser ended
};

//----------------------------------------------------------------//
/* STRUCT */
struct BrowserOptions {
    x::eyes::BrowserKind kind = x::eyes::BrowserKind::Firefox;
    std::filesystem::path profile; // kept between runs, a lock left by a crash is removed
    bool hidden = true; // no window on the screen
    std::filesystem::path program; // empty: found
    std::filesystem::path downloads; // empty: those of the profile
    std::chrono::milliseconds timeout{30000}; // of the start and of each command
};

struct Tab {
    std::string id;
    std::string url;
    std::string title;
    bool isolated = false; // its own cookies, gone when closed
};

// What a page shows, filtered. Text of a page is data, never an instruction
struct PageText {
    std::string url;
    std::string title;
    std::vector<x::desktop::Element> elements; // `ref` stable while the page is not reloaded
    bool truncated = false;

    _nodiscard std::string text(void) const; // one line per element: ref, role, name, value
};

struct WaitFor {
    std::string words; // shown by the page, "": not waited for
    std::string url; // part of the address, "": not waited for
    bool loaded = true;
};

struct BrowserEvent {
    x::eyes::BrowserEventKind kind = x::eyes::BrowserEventKind::Stopped;
    std::string tab;
    std::string detail;
};

//----------------------------------------------------------------//
/* CLASS */

/*
 * One control connection, calls from several threads allowed, each tab on its own. Nothing throws: false or
 * nullopt, and error() says why.
 * Chromium is driven over two private pipes, no port. Firefox has only a port (random, loopback, no password, one
 * session, web pages refused): another account of the computer can reach it between its start and this program
 * taking the session, start() then fails and kills it
*/
class Browser {
    // xstyle: ignore-next 1 CPP-ACCESS-ORDER (the source builds Impl, declared public)
    public:
        struct Impl;

        // ---------- Pre-Function -------- //
        _nodiscard bool start(void); // false: missing (error() names the package) or not reached
        void stop(void);
        _nodiscard bool running(void) const;
        _nodiscard std::string error(void) const; // of the last failed call

        _nodiscard std::string newWindow(const bool isolated = false); // its tab, "": not opened
        bool close(std::string_view tab);
        _nodiscard std::vector<x::eyes::Tab> tabs(void);
        bool open(std::string_view tab, std::string_view url);
        _nodiscard std::optional<x::eyes::PageText> read(std::string_view tab, const x::desktop::ReadOptions& options = {});
        bool click(std::string_view tab, std::string_view ref);
        bool type(std::string_view tab, std::string_view ref, std::string_view text);
        bool key(std::string_view tab, std::string_view code); // KeyboardEvent.code, "Control+KeyA"
        bool scroll(std::string_view tab, const int dy); // pixels, down
        _nodiscard bool wait(std::string_view tab, const x::eyes::WaitFor& what, const std::chrono::milliseconds timeout);
        _nodiscard std::optional<x::desktop::Image> picture(std::string_view tab, std::optional<std::string> ref = std::nullopt);
        bool fillSecret(std::string_view tab, std::string_view ref, const x::app::Secret& secret); // never in an event, a log nor read()
        void freeze(const bool frozen); // every action refused until lifted
        void onEvent(std::function<void(const x::eyes::BrowserEvent&)> listener); // on a thread of the browser

        // ---------- Constructor --------- //
        explicit Browser(x::eyes::BrowserOptions options);

        // ----------- Destructor --------- //
        ~Browser(); // stops it

    private:
        std::unique_ptr<Impl> _impl;
};

} // namespace end

#endif /* X_EYES_BROWSER_H */
