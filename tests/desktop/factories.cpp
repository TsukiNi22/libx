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
##  @file factories.cpp

File Description:
##  Unit tests of what is refused without a desktop: nothing real is reached
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "x/desktop/accessibility/IAccessibility.hpp"
#include "x/desktop/hidden/HiddenDesktop.hpp"
#include "x/desktop/screen/IScreen.hpp"
#include "x/desktop/input/HotKey.hpp"
#include "x/desktop/audio/audio.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------- Tools ------------------------------- */

// The session of a hidden desktop, as HiddenDesktop::session() gives it
static x::desktop::Session hidden_session(void)
{
    #ifdef _WIN32
        return {x::desktop::DisplayServer::Windows, x::desktop::Compositor::Unknown, false, "x-hidden-1-0"};
    #else
        return {x::desktop::DisplayServer::Wayland, x::desktop::Compositor::Sway, false, "/tmp/x-hidden-test/sway.sock"};
    #endif
}

/* ------------------------------- Factories ------------------------------- */

TEST(DesktopFactories, NothingWithoutASession)
{
    std::string error;
    x::desktop::ScreenOptions options;
    options.session = {};

    EXPECT_EQ(x::desktop::create_screen(options, error), nullptr);
    EXPECT_NE(error, "");
    error.clear();
    EXPECT_EQ(x::desktop::create_accessibility({}, error), nullptr);
    EXPECT_NE(error, "");
    error.clear();
    EXPECT_EQ(x::desktop::register_hotkey("Super+Backspace", [](int) { /* Nothing */ }, error, {}), nullptr);
    EXPECT_NE(error, "");
}

TEST(DesktopFactories, AHotKeyNotUnderstoodIsRefused)
{
    std::string error;

    EXPECT_EQ(x::desktop::register_hotkey("nothing", [](int) { /* Nothing */ }, error, {}), nullptr);
    EXPECT_NE(error, "");
}

TEST(DesktopFactories, AHiddenSessionNeverReachesTheRealDesktop)
{
    #ifdef __APPLE__
        GTEST_SKIP() << "no hidden desktop on macOS";
    #endif
    std::string error;
    x::desktop::ScreenOptions options;
    options.session = hidden_session();

    EXPECT_EQ(x::desktop::create_screen(options, error), nullptr);
    EXPECT_NE(error.find("hidden"), std::string::npos) << error;
    EXPECT_EQ(x::desktop::create_injector({.screen = {800, 600}, .session = hidden_session()}, error), nullptr);
    EXPECT_NE(error.find("hidden"), std::string::npos) << error;
    EXPECT_EQ(x::desktop::create_accessibility(hidden_session(), error), nullptr);
    EXPECT_NE(error.find("hidden"), std::string::npos) << error;
    EXPECT_EQ(x::desktop::register_hotkey("Super+Backspace", [](int) { /* Nothing */ }, error, hidden_session()), nullptr);
    EXPECT_NE(error.find("hidden"), std::string::npos) << error;
}

TEST(DesktopFactories, AHiddenDesktopThatCannotBeMadeSaysWhy)
{
    std::string error;

    EXPECT_EQ(x::desktop::HiddenDesktop::create({.size = {0, 0}, .compositor = "", .masks = {}}, error), nullptr);
    EXPECT_NE(error, "");
    #ifdef __linux__
        error.clear();
        EXPECT_EQ(x::desktop::HiddenDesktop::create({.size = {800, 600}, .compositor = "x-no-such-compositor", .masks = {}}, error), nullptr);
        EXPECT_NE(error.find("x-no-such-compositor"), std::string::npos) << error;
    #endif
}

TEST(DesktopFactories, ARateOfSoundOutOfRange)
{
    std::string error;

    EXPECT_EQ(x::desktop::create_audio_input({.rate = 1}, [](std::span<const std::int16_t>) { /* Nothing */ }, error), nullptr);
    EXPECT_NE(error, "");
    error.clear();
    EXPECT_EQ(x::desktop::create_audio_output({.rate = 1000000}, error), nullptr);
    EXPECT_NE(error, "");
}
