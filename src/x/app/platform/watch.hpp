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
##  @file watch.hpp

File Description:
##  Changes of files told by the system, one version per platform
\**************************************************************/

#ifndef X_APP_PLATFORM_WATCH_H
    #define X_APP_PLATFORM_WATCH_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>           // _nodiscard
    #include "x/app/watch/FileWatch.hpp" // x::app::Change
    #include <filesystem>                // std::filesystem::path
    #include <chrono>                    // std::chrono::milliseconds
    #include <memory>                    // std::unique_ptr
    #include <string>                    // std::string
    #include <vector>                    // std::vector

// Internal: inotify (Linux), ReadDirectoryChangesW (Windows), a look at intervals (macOS)
namespace x::app::platform { // namespace start

//----------------------------------------------------------------//
/* CLASS */

class IWatcher {
    public:
        // ---------- Pre-Function -------- //
        // "" or why it is not watched
        _nodiscard virtual std::string watch(const std::filesystem::path& path, const bool recursive) = 0;
        // Changes as the system tells them, waited for at most `timeout` (negative: until one). false: woken
        _nodiscard virtual bool wait(const std::chrono::milliseconds timeout, std::vector<x::app::Change>& changes) = 0;
        virtual void wake(void) = 0; // from another thread, for good

        // ----------- Destructor --------- //
        virtual ~IWatcher() = default;
};

//----------------------------------------------------------------//
/* PROTOTYPE */
_nodiscard std::unique_ptr<x::app::platform::IWatcher> make_watcher(void);

} // namespace end

#endif /* X_APP_PLATFORM_WATCH_H */
