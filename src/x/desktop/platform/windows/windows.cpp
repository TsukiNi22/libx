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
##  Top level windows of Windows
\**************************************************************/

#define WIN32_LEAN_AND_MEAN
#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/platform/windows/wide.hpp"
#include "x/desktop/window/IWindows.hpp"
#include <windows.h>
#include <optional>

//----------------------------------------------------------------//
/* DEFINE */

#define CLOAKED_ATTRIBUTE 14 // DWMWA_CLOAKED

//----------------------------------------------------------------//
/* CLASS */

class WinWindows final: public x::desktop::IWindows {
    public:
        // ---------- Pre-Function -------- //
        _nodiscard std::vector<x::desktop::WindowInfo> list(void) override;
        _nodiscard std::optional<x::desktop::WindowInfo> info(const std::uint64_t id) override;
        bool activate(const std::uint64_t id) override;
        bool place(const std::uint64_t id, const x::desktop::Rect& frame) override;
        bool close(const std::uint64_t id) override;
        _nodiscard std::optional<std::uint64_t> focused(void) override;

        // ------------ Function ---------- //
        _nodiscard std::string name(void) const override {return "win32";};
};

//----------------------------------------------------------------//
/* TOOLS */

_hot static HWND handle_of(const std::uint64_t id)
{
    return reinterpret_cast<HWND>(static_cast<std::uintptr_t>(id));
}

// Hidden by the compositor (other virtual desktop, suspended store application)
_cold static bool cloaked(const HWND window)
{
    // xstyle: ignore-next 1 CPP-C-CAST (function pointer type, not a cast)
    using Attribute = HRESULT (WINAPI*)(HWND, DWORD, PVOID, DWORD);
    static const Attribute attribute = [](void) -> Attribute {
        const HMODULE module = ::LoadLibraryW(L"dwmapi.dll");
        if (module == nullptr) return nullptr;
        return reinterpret_cast<Attribute>(reinterpret_cast<void*>(::GetProcAddress(module, "DwmGetWindowAttribute")));
    }();
    DWORD value = 0;

    return attribute != nullptr && attribute(window, CLOAKED_ATTRIBUTE, &value, sizeof(value)) == S_OK && value != 0;
}

_cold static std::string program_of(const DWORD pid)
{
    const HANDLE process = ::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    wchar_t path[MAX_PATH];
    DWORD size = MAX_PATH;
    std::string name;

    if (process == nullptr) return name;
    if (::QueryFullProcessImageNameW(process, 0, path, &size)) {
        std::wstring_view image(path, size);
        image.remove_prefix(image.find_last_of(L'\\') + 1); // npos + 1 = 0
        name = x::desktop::from_wide(image);
    }
    (void)::CloseHandle(process);
    return name;
}

// The windows a user sees in the task bar, nullopt for the others
_cold static std::optional<x::desktop::WindowInfo> describe(const HWND window)
{
    x::desktop::WindowInfo info;
    DWORD pid = 0;
    RECT rect = {};

    if (!::IsWindow(window) || !::IsWindowVisible(window) || ::GetWindow(window, GW_OWNER) != nullptr) return std::nullopt;
    if ((::GetWindowLongW(window, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) != 0 || cloaked(window)) return std::nullopt;

    const int length = ::GetWindowTextLengthW(window);
    if (length <= 0) return std::nullopt;
    std::wstring title(static_cast<std::size_t>(length) + 1, L'\0');
    title.resize(static_cast<std::size_t>(::GetWindowTextW(window, title.data(), length + 1)));

    (void)::GetWindowThreadProcessId(window, &pid);
    (void)::GetWindowRect(window, &rect);
    info.id = static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(window));
    info.title = x::desktop::from_wide(title);
    info.app = program_of(pid);
    info.pid = static_cast<long long>(pid);
    info.frame = {rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top};
    return info;
}

static BOOL CALLBACK add_window(const HWND window, const LPARAM data)
{
    std::vector<x::desktop::WindowInfo>& windows = *reinterpret_cast<std::vector<x::desktop::WindowInfo>*>(data);

    if (::IsIconic(window)) return TRUE;
    if (std::optional<x::desktop::WindowInfo> info = describe(window)) windows.push_back(std::move(*info));
    return TRUE;
}

//----------------------------------------------------------------//
/* FUNCTION */

std::vector<x::desktop::WindowInfo> WinWindows::list(void)
{
    std::vector<x::desktop::WindowInfo> windows;

    (void)::EnumWindows(&add_window, reinterpret_cast<LPARAM>(&windows));
    return windows;
}

std::optional<x::desktop::WindowInfo> WinWindows::info(const std::uint64_t id) // xstyle: ignore CPP-SINGLE-STATEMENT (needs windows.h)
{
    return describe(handle_of(id)); // also the minimized ones
}

bool WinWindows::activate(const std::uint64_t id)
{
    const HWND window = handle_of(id);

    if (!::IsWindow(window)) return false;
    if (::IsIconic(window)) (void)::ShowWindow(window, SW_RESTORE);
    return ::SetForegroundWindow(window) != 0;
}

bool WinWindows::place(const std::uint64_t id, const x::desktop::Rect& frame)
{
    const HWND window = handle_of(id);

    if (!::IsWindow(window)) return false;
    if (::IsIconic(window) || ::IsZoomed(window)) (void)::ShowWindow(window, SW_RESTORE);
    return ::SetWindowPos(window, nullptr, frame.x, frame.y, frame.width, frame.height, SWP_NOZORDER | SWP_NOACTIVATE) != 0;
}

bool WinWindows::close(const std::uint64_t id)
{
    const HWND window = handle_of(id);

    return ::IsWindow(window) && ::PostMessageW(window, WM_CLOSE, 0, 0) != 0;
}

std::optional<std::uint64_t> WinWindows::focused(void)
{
    HWND window = ::GetForegroundWindow();

    if (window != nullptr && !describe(window)) window = ::GetAncestor(window, GA_ROOTOWNER); // a dialog: its window
    if (window == nullptr) return std::nullopt;

    const std::optional<x::desktop::WindowInfo> info = describe(window);
    if (!info) return std::nullopt;
    return info->id;
}

std::unique_ptr<x::desktop::IWindows> x::desktop::create_windows(const x::desktop::WindowsOptions& options, std::string& error)
{
    error.clear();
    if (options.session.display != x::desktop::DisplayServer::Windows) {
        error = "no graphical session";
        return nullptr;
    }
    return std::make_unique<WinWindows>();
}
