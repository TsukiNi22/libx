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
##  @file unavailable.cpp

File Description:
##  What an agent sees and does, not available on macOS yet
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/accessibility/IAccessibility.hpp"
#include "x/desktop/notifications/Notifications.hpp"
#include "x/desktop/hidden/HiddenDesktop.hpp"
#include "x/desktop/screen/IScreen.hpp"
#include "x/desktop/input/HotKey.hpp"
#include "x/desktop/audio/audio.hpp"

//----------------------------------------------------------------//
/* DEFINE */

#define UNAVAILABLE "not available on macOS"

//----------------------------------------------------------------//
/* STRUCT */

struct x::desktop::HiddenDesktop::Impl {
};

struct x::desktop::Notifications::Impl {
};

//----------------------------------------------------------------//
/* FUNCTION */

/* screen, accessibility, hot key, sound */
std::unique_ptr<x::desktop::IScreen> x::desktop::create_screen(const x::desktop::ScreenOptions& options, std::string& error)
{
    (void)options;
    error = UNAVAILABLE;
    return nullptr;
}

std::unique_ptr<x::desktop::IAccessibility> x::desktop::create_accessibility(const x::desktop::Session& session, std::string& error,
    const x::desktop::ShellExtension& shell)
{
    (void)session;
    (void)shell;
    error = UNAVAILABLE;
    return nullptr;
}

std::unique_ptr<x::desktop::HotKey> x::desktop::register_hotkey(std::string_view combination, std::function<void(int)> pressed,
    std::string& error, const x::desktop::Session& session)
{
    (void)combination;
    (void)pressed;
    (void)session;
    error = UNAVAILABLE;
    return nullptr;
}

std::unique_ptr<x::desktop::IAudioInput> x::desktop::create_audio_input(const x::desktop::AudioOptions& options,
    std::function<void(std::span<const std::int16_t>)> piece, std::string& error)
{
    (void)options;
    (void)piece;
    error = UNAVAILABLE;
    return nullptr;
}

std::unique_ptr<x::desktop::IAudioOutput> x::desktop::create_audio_output(const x::desktop::AudioOptions& options, std::string& error)
{
    (void)options;
    error = UNAVAILABLE;
    return nullptr;
}

/* notifications: none is read */
x::desktop::Notifications::Notifications(std::function<void(const x::desktop::Notice&)> listener, const std::size_t kept)
{
    (void)listener;
    (void)kept;
}

x::desktop::Notifications::~Notifications() = default;

std::vector<x::desktop::Notice> x::desktop::Notifications::recent(void) const
{
    return {};
}

std::string x::desktop::Notifications::error(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (never inline, one per system)
{
    return UNAVAILABLE;
}

/* hidden desktop: never made, the methods are only there to link */
x::desktop::HiddenDesktop::HiddenDesktop(std::unique_ptr<Impl> impl): _impl{std::move(impl)}
{
    /* Nothing */
}

x::desktop::HiddenDesktop::~HiddenDesktop() = default;

std::unique_ptr<x::desktop::HiddenDesktop> x::desktop::HiddenDesktop::create(const x::desktop::HiddenOptions& options, std::string& error)
{
    (void)options;
    error = UNAVAILABLE;
    return nullptr;
}

x::desktop::Session x::desktop::HiddenDesktop::session(void) const
{
    return {x::desktop::DisplayServer::None, x::desktop::Compositor::Unknown, false, ""};
}

std::map<std::string, std::string> x::desktop::HiddenDesktop::environment(void) const
{
    return {};
}

bool x::desktop::HiddenDesktop::start(const std::string& program, const std::vector<std::string>& args, std::string& error)
{
    (void)program;
    (void)args;
    error = UNAVAILABLE;
    return false;
}

std::unique_ptr<x::desktop::IScreen> x::desktop::HiddenDesktop::screen(void) // xstyle: ignore CPP-SINGLE-STATEMENT (never inline, one per system)
{
    return nullptr;
}

std::unique_ptr<x::desktop::IInjector> x::desktop::HiddenDesktop::injector(void) // xstyle: ignore CPP-SINGLE-STATEMENT (never inline, one per system)
{
    return nullptr;
}

std::unique_ptr<x::desktop::IWindows> x::desktop::HiddenDesktop::windows(void) // xstyle: ignore CPP-SINGLE-STATEMENT (never inline, one per system)
{
    return nullptr;
}

std::size_t x::desktop::HiddenDesktop::memory(void) const // xstyle: ignore CPP-SINGLE-STATEMENT (never inline, one per system)
{
    return 0;
}
