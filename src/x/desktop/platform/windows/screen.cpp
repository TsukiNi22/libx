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
##  @file screen.cpp

File Description:
##  Pictures of the screen with GDI, per monitor pixels
\**************************************************************/

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
    #define NOMINMAX
#endif
#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/windows/wide.hpp"
#include "x/desktop/screen/camera.hpp"
#include "x/desktop/hidden/mark.hpp"
#include <windows.h>

//----------------------------------------------------------------//
/* DEFINE */
#define EFFECTIVE_DPI 0 // MDT_EFFECTIVE_DPI
#define BASE_DPI 96.0

//----------------------------------------------------------------//
/* TOOLS */

// A function of a library that older systems have not
template<typename Fn>
_cold static Fn optional_function(const wchar_t* library, const char* name)
{
    const HMODULE module = ::LoadLibraryW(library);

    if (module == nullptr) return nullptr;
    return reinterpret_cast<Fn>(reinterpret_cast<void*>(::GetProcAddress(module, name)));
}

_cold static double scale_of(const HMONITOR monitor)
{
    // xstyle: ignore-next 1 CPP-C-CAST (function pointer type, not a cast)
    using Dpi = HRESULT (WINAPI*)(HMONITOR, int, UINT*, UINT*);
    static const Dpi dpi = optional_function<Dpi>(L"shcore.dll", "GetDpiForMonitor");
    UINT x = 0;
    UINT y = 0;

    if (dpi == nullptr || dpi(monitor, EFFECTIVE_DPI, &x, &y) != S_OK || x == 0) return 1.0;
    return x / BASE_DPI;
}

static BOOL CALLBACK add_monitor(const HMONITOR handle, const HDC context, const LPRECT rect, const LPARAM data)
{
    std::vector<x::desktop::Monitor>& monitors = *reinterpret_cast<std::vector<x::desktop::Monitor>*>(data);
    MONITORINFOEXW info = {};

    (void)context;
    (void)rect;
    info.cbSize = sizeof(info);
    if (!::GetMonitorInfoW(handle, &info)) return TRUE;
    monitors.push_back({x::desktop::from_wide(info.szDevice), {info.rcMonitor.left, info.rcMonitor.top,
        info.rcMonitor.right - info.rcMonitor.left, info.rcMonitor.bottom - info.rcMonitor.top},
        scale_of(handle), (info.dwFlags & MONITORINFOF_PRIMARY) != 0});
    return TRUE;
}

//----------------------------------------------------------------//
/* CLASS */

class GdiCamera final: public x::desktop::ICamera {
    private:
        x::desktop::WindowFrames _frames;

    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::Monitor> monitors(void) override;
        _nodiscard std::optional<x::desktop::Image> capture(const x::desktop::Rect& area, std::string& error) override;
        _nodiscard std::shared_ptr<void> scope(void) override;

        // ------------ Function ---------- //
        _nodiscard std::optional<x::desktop::Rect> frameOf(const std::uint64_t id, std::string& error) override {return this->_frames.of(id, error);};
        _nodiscard std::string name(void) const override                                                        {return "win32";};

        // ---------- Constructor --------- //
        explicit GdiCamera(const x::desktop::WindowsOptions& windows): _frames{windows} { /* Nothing */ };
};

//----------------------------------------------------------------//
/* FUNCTION */

// Physical pixels on every monitor, whatever the manifest of the application says
std::shared_ptr<void> GdiCamera::scope(void)
{
    // xstyle: ignore-next 1 CPP-C-CAST (function pointer type, not a cast)
    using Aware = HANDLE (WINAPI*)(HANDLE);
    static const Aware aware = optional_function<Aware>(L"user32.dll", "SetThreadDpiAwarenessContext");

    if (aware == nullptr) return {};

    // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
    const HANDLE before = aware(reinterpret_cast<HANDLE>(static_cast<std::intptr_t>(-4)));
    if (before == nullptr) return {};
    return std::shared_ptr<void>(before, [](void* context) {(void)aware(context);});
}

std::vector<x::desktop::Monitor> GdiCamera::monitors(void)
{
    std::vector<x::desktop::Monitor> monitors;

    (void)::EnumDisplayMonitors(nullptr, nullptr, &add_monitor, reinterpret_cast<LPARAM>(&monitors));
    return monitors;
}

std::optional<x::desktop::Image> GdiCamera::capture(const x::desktop::Rect& area, std::string& error)
{
    x::desktop::Image image = x::desktop::black_image(area.width, area.height);
    BITMAPINFO info = {};
    void* pixels = nullptr;

    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = area.width;
    info.bmiHeader.biHeight = -area.height; // lines from the top
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;

    const HDC screen = ::GetDC(nullptr);
    const HDC memory = screen != nullptr ? ::CreateCompatibleDC(screen) : nullptr;
    const HBITMAP bitmap = memory != nullptr ? ::CreateDIBSection(memory, &info, DIB_RGB_COLORS, &pixels, nullptr, 0) : nullptr;
    bool done = false;

    if (bitmap != nullptr && !image.empty()) {
        const HGDIOBJ previous = ::SelectObject(memory, bitmap);
        done = ::BitBlt(memory, 0, 0, area.width, area.height, screen, area.x, area.y, SRCCOPY | CAPTUREBLT) != 0;
        (void)::GdiFlush();
        const std::uint8_t* bgra = static_cast<const std::uint8_t*>(pixels);
        for (std::size_t i = 0; done && i < image.rgba.size(); i += 4) {
            image.rgba[i] = bgra[i + 2];
            image.rgba[i + 1] = bgra[i + 1];
            image.rgba[i + 2] = bgra[i];
        }
        (void)::SelectObject(memory, previous);
    }
    if (bitmap != nullptr) (void)::DeleteObject(bitmap);
    if (memory != nullptr) (void)::DeleteDC(memory);
    if (screen != nullptr) (void)::ReleaseDC(nullptr, screen);

    if (!done) {
        error = "Windows gave no picture (locked session or secure desktop)";
        return std::nullopt;
    }
    return image;
}

std::unique_ptr<x::desktop::IScreen> x::desktop::create_screen(const x::desktop::ScreenOptions& options, std::string& error)
{
    error.clear();
    if (x::desktop::is_hidden_session(options.session)) {
        error = "a hidden desktop: use HiddenDesktop::screen()";
        return nullptr;
    }
    if (options.session.display != x::desktop::DisplayServer::Windows) {
        error = "no graphical session";
        return nullptr;
    }
    return x::desktop::create_masked_screen(std::make_unique<GdiCamera>(x::desktop::WindowsOptions{options.session, options.shell}), options.masks);
}
