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
##  @file windows.cpp

File Description:
##  Windows of macOS: listed, moved only with a permission libx does not ask
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/macos/text.hpp"
#include "x/desktop/window/IWindows.hpp"
#include <ApplicationServices/ApplicationServices.h>

//----------------------------------------------------------------//
/* CLASS */

class QuartzWindows final: public x::desktop::IWindows {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::WindowInfo> list(void) override;
        _nodiscard std::optional<std::uint64_t> focused(void) override;

        // ------------ Function ---------- //
        /* Quartz only lists */
        bool activate(const std::uint64_t id) override                             {(void)id; return false;};
        bool place(const std::uint64_t id, const x::desktop::Rect& frame) override {(void)id; (void)frame; return false;};
        bool close(const std::uint64_t id) override                                {(void)id; return false;};
        _nodiscard std::string name(void) const override                           {return "quartz";};
};

//----------------------------------------------------------------//
/* TOOLS */

_cold static long long number_of(const CFDictionaryRef window, const CFStringRef key)
{
    const CFNumberRef value = static_cast<CFNumberRef>(::CFDictionaryGetValue(window, key));
    long long number = 0;

    if (value != nullptr) (void)::CFNumberGetValue(value, kCFNumberLongLongType, &number);
    return number;
}

//----------------------------------------------------------------//
/* FUNCTION */

std::vector<x::desktop::WindowInfo> QuartzWindows::list(void)
{
    const CFArrayRef all = ::CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID);
    std::vector<x::desktop::WindowInfo> windows;

    if (all == nullptr) return windows;
    for (CFIndex i = 0; i < ::CFArrayGetCount(all); ++i) {
        const CFDictionaryRef entry = static_cast<CFDictionaryRef>(::CFArrayGetValueAtIndex(all, i));
        if (number_of(entry, kCGWindowLayer) != 0) continue; // menus, dock

        x::desktop::WindowInfo window;
        CGRect bounds = {};
        const CFDictionaryRef box = static_cast<CFDictionaryRef>(::CFDictionaryGetValue(entry, kCGWindowBounds));
        if (box != nullptr) (void)::CGRectMakeWithDictionaryRepresentation(box, &bounds);
        window.id = static_cast<std::uint64_t>(number_of(entry, kCGWindowNumber));
        window.app = x::desktop::from_cf(static_cast<CFStringRef>(::CFDictionaryGetValue(entry, kCGWindowOwnerName)));
        window.title = x::desktop::from_cf(static_cast<CFStringRef>(::CFDictionaryGetValue(entry, kCGWindowName)));
        // The titles need the screen recording permission
        if (window.title.empty()) window.title = window.app;
        window.pid = number_of(entry, kCGWindowOwnerPID);
        window.frame = {static_cast<int>(bounds.origin.x), static_cast<int>(bounds.origin.y),
            static_cast<int>(bounds.size.width), static_cast<int>(bounds.size.height)};
        windows.push_back(std::move(window));
    }
    ::CFRelease(all);
    return windows;
}

// The list is in stacking order: the front one has the keyboard
std::optional<std::uint64_t> QuartzWindows::focused(void)
{
    const std::vector<x::desktop::WindowInfo> windows = this->list();

    if (windows.empty()) return std::nullopt;
    return windows.front().id;
}

std::unique_ptr<x::desktop::IWindows> x::desktop::create_windows(const x::desktop::WindowsOptions& options, std::string& error)
{
    error.clear();
    if (options.session.display != x::desktop::DisplayServer::Quartz) {
        error = "no graphical session";
        return nullptr;
    }
    return std::make_unique<QuartzWindows>();
}
